#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace pc {
struct BatteryReading {
    std::uint8_t percent{};
    bool charging{false};
};

// Parser-only contract. Device drivers cannot transmit HID reports through this API.
class PassiveInputDriver {
public:
    virtual ~PassiveInputDriver() = default;
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    [[nodiscard]] virtual bool matches(std::uint16_t vid, std::uint16_t pid,
                                       int interface_number, std::uint16_t usage_page) const noexcept = 0;
    [[nodiscard]] virtual std::optional<BatteryReading> parse(std::span<const std::uint8_t> report) const noexcept = 0;
};
}
