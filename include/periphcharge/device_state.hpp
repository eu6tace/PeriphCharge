#pragma once

#include "periphcharge/driver.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pc {

enum class ReadingState : std::uint8_t {
    Disconnected,
    NoReading,
    Fresh,
    Stale,
};

struct DiscoveredDevice {
    std::string path;
    std::string name;
    std::uint16_t vid{};
    std::uint16_t pid{};
    int interface_number{-1};
    std::uint16_t usage_page{};
};

struct DeviceView {
    DiscoveredDevice device;
    bool connected{};
    std::optional<BatteryReading> battery;
    std::uint64_t last_report_ms{};
    ReadingState reading_state{ReadingState::NoReading};
};

struct DeviceChangeSet {
    // Includes newly discovered devices and devices returning on the same HID path.
    std::vector<DiscoveredDevice> arrived;
    // Devices that were connected before this reconciliation and are now absent.
    std::vector<DiscoveredDevice> removed;
};

// UI/monitor-thread-owned state. Callers must serialize access when crossing threads.
// Reconciliation never opens a device and never sends HID reports.
class DeviceStateStore final {
public:
    [[nodiscard]] DeviceChangeSet reconcile(const std::vector<DiscoveredDevice>& discovered) {
        DeviceChangeSet changes;
        std::vector<std::string> previously_connected;
        previously_connected.reserve(entries_.size());

        for (auto& entry : entries_) {
            if (entry.connected) previously_connected.push_back(entry.device.path);
            entry.connected = false;
        }

        // HID enumeration can expose multiple collections for a physical device.
        // Keep one state entry per exact path; ignore duplicate path rows in a snapshot.
        std::vector<std::string_view> seen_paths;
        seen_paths.reserve(discovered.size());
        for (const auto& device : discovered) {
            if (device.path.empty()) continue;
            if (std::find(seen_paths.begin(), seen_paths.end(), device.path) != seen_paths.end())
                continue;
            seen_paths.push_back(device.path);

            auto it = std::find_if(entries_.begin(), entries_.end(),
                [&](const Entry& entry) { return entry.device.path == device.path; });
            if (it == entries_.end()) {
                entries_.push_back(Entry{device, true, std::nullopt, 0});
                changes.arrived.push_back(device);
            } else {
                const bool was_connected = std::find(
                    previously_connected.begin(), previously_connected.end(), device.path)
                    != previously_connected.end();
                if (!was_connected) changes.arrived.push_back(device);
                it->device = device;
                it->connected = true;
            }
        }

        for (const auto& path : previously_connected) {
            const auto it = std::find_if(entries_.begin(), entries_.end(),
                [&](const Entry& entry) { return entry.device.path == path; });
            if (it != entries_.end() && !it->connected)
                changes.removed.push_back(it->device);
        }
        return changes;
    }

    [[nodiscard]] bool update_reading(std::string_view path, BatteryReading reading,
                                      std::uint64_t now_ms) {
        if (reading.percent > 100) return false;
        const auto it = std::find_if(entries_.begin(), entries_.end(),
            [&](const Entry& entry) { return entry.device.path == path; });
        if (it == entries_.end() || !it->connected) return false;
        it->battery = reading;
        it->last_report_ms = now_ms;
        return true;
    }

    [[nodiscard]] std::vector<DeviceView> snapshot(std::uint64_t now_ms,
                                                    std::uint64_t stale_after_ms = 120000) const {
        std::vector<DeviceView> result;
        result.reserve(entries_.size());
        for (const auto& entry : entries_) {
            ReadingState state = ReadingState::NoReading;
            if (!entry.connected) {
                state = ReadingState::Disconnected;
            } else if (entry.battery) {
                state = (now_ms >= entry.last_report_ms &&
                         now_ms - entry.last_report_ms > stale_after_ms)
                    ? ReadingState::Stale : ReadingState::Fresh;
            }
            result.push_back(DeviceView{entry.device, entry.connected, entry.battery,
                                        entry.last_report_ms, state});
        }
        return result;
    }

private:
    struct Entry {
        DiscoveredDevice device;
        bool connected{};
        std::optional<BatteryReading> battery;
        std::uint64_t last_report_ms{};
    };
    std::vector<Entry> entries_;
};

} // namespace pc
