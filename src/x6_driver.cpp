#include "periphcharge/x6_driver.hpp"

namespace pc {
bool AttackSharkX6Driver::matches(std::uint16_t vid, std::uint16_t pid,
                                  int interface_number, std::uint16_t usage_page) const noexcept {
    return vid == 0x1D57 && pid == 0xFA62 && interface_number == 2 && usage_page == 0x000A;
}

std::optional<BatteryReading> AttackSharkX6Driver::parse(std::span<const std::uint8_t> report) const noexcept {
    if (report.size() < 5 || report[0] != 0x03 || report[1] != 0x55 ||
        report[2] != 0x40 || report[3] != 0x01 || report[4] > 100) {
        return std::nullopt;
    }
    return BatteryReading{report[4], false};
}
}
