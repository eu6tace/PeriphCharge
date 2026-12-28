#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace pc {

// Per-device notification latch. Notify once at/below threshold; re-arm only
// after the reading recovers to threshold + hysteresis.
class LowBatteryPolicy final {
public:
    [[nodiscard]] bool observe(const std::string& device_key, std::uint8_t percent,
                               std::uint8_t threshold = 20,
                               std::uint8_t hysteresis = 5) {
        if (percent > 100 || threshold > 100) return false;
        const auto rearm = static_cast<unsigned>(threshold) + hysteresis;
        auto [it, inserted] = armed_.try_emplace(device_key, true);
        (void)inserted;
        if (static_cast<unsigned>(percent) >= rearm) {
            it->second = true;
            return false;
        }
        if (percent <= threshold && it->second) {
            it->second = false;
            return true;
        }
        return false;
    }

private:
    std::unordered_map<std::string, bool> armed_;
};

} // namespace pc
