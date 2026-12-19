#pragma once
#include "periphcharge/driver.hpp"

namespace pc {
class AttackSharkX6Driver final : public PassiveInputDriver {
public:
    [[nodiscard]] std::string_view name() const noexcept override { return "Attack Shark X6 (passive HID)"; }
    [[nodiscard]] bool matches(std::uint16_t vid, std::uint16_t pid,
                               int interface_number, std::uint16_t usage_page) const noexcept override;
    [[nodiscard]] std::optional<BatteryReading> parse(std::span<const std::uint8_t> report) const noexcept override;
};
}
