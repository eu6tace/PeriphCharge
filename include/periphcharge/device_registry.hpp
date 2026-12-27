#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace pc {
enum class SupportState : std::uint8_t { Experimental, DetectOnly };

struct DeviceIdentity {
    std::uint16_t vid;
    std::uint16_t pid;
    std::string_view name;
    SupportState state;
    // -1 means no interface constraint is known for catalog identification.
    std::int32_t interface_number;
    std::uint16_t usage_page;
};

inline constexpr std::array<DeviceIdentity, 8> kKnownDevices{{
    {0x1D57, 0xFA62, "Attack Shark X6 2.4 GHz receiver", SupportState::Experimental, 2, 0x000A},
    {0x1D57, 0xFA56, "Attack Shark X6 wired", SupportState::DetectOnly, -1, 0},
    {0x0C45, 0x8009, "AJAZZ AK820 Pro (revision 8009)", SupportState::DetectOnly, -1, 0},
    {0x0C45, 0x800A, "AJAZZ AK820 Pro (revision 800A)", SupportState::DetectOnly, -1, 0},
    {0x0C45, 0x880D, "AJAZZ AK820 Pro (revision 880D)", SupportState::DetectOnly, -1, 0},
    {0x0C45, 0xFDFD, "AJAZZ AK820 Pro (revision FDFD)", SupportState::DetectOnly, -1, 0},
    {0x046D, 0x0ADF, "Logitech G435 receiver (revision 0ADF)", SupportState::DetectOnly, -1, 0},
    {0x046D, 0x0ACB, "Logitech G435 receiver (revision 0ACB)", SupportState::DetectOnly, -1, 0},
}};

[[nodiscard]] constexpr const DeviceIdentity* findKnownDevice(
    std::uint16_t vid, std::uint16_t pid) noexcept {
    for (const auto& device : kKnownDevices) {
        if (device.vid == vid && device.pid == pid) return &device;
    }
    return nullptr;
}
}
