#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace pc {

enum class SupportKind : std::uint8_t {
    PassiveBattery,
    DetectionOnly,
    UnknownRevision
};

struct DeviceDescriptor {
    std::uint16_t vendor_id;
    std::uint16_t product_id;
    std::string_view family;
    std::string_view revision;
    SupportKind support;
};

// This catalog identifies hardware only. It never authorizes HID output or
// feature-report writes. PassiveBattery means a separate passive parser exists.
inline constexpr std::array<DeviceDescriptor, 9> kKnownDevices{{
    {0x1D57, 0xFA62, "Attack Shark X6", "2.4 GHz receiver", SupportKind::PassiveBattery},
    {0x1D57, 0xFA56, "Attack Shark X6", "wired", SupportKind::DetectionOnly},
    {0x0C45, 0x8009, "AJAZZ AK820 Pro", "reported wired revision", SupportKind::DetectionOnly},
    {0x0C45, 0x800A, "AJAZZ AK820 Pro", "alternate revision", SupportKind::DetectionOnly},
    {0x0C45, 0x880D, "AJAZZ AK820 Pro", "newer revision", SupportKind::DetectionOnly},
    {0x0C45, 0xFDFD, "AJAZZ AK820 Pro", "reported 2.4 GHz receiver", SupportKind::DetectionOnly},
    {0x046D, 0x0ADF, "Logitech G435", "receiver revision A", SupportKind::DetectionOnly},
    {0x046D, 0x0ACB, "Logitech G435", "receiver revision B", SupportKind::DetectionOnly},
    {0x046D, 0x0AE0, "Logitech G435", "unverified alternate ID", SupportKind::DetectionOnly}
}};

constexpr const DeviceDescriptor* FindKnownDevice(std::uint16_t vid, std::uint16_t pid) noexcept {
    for (const auto& device : kKnownDevices) {
        if (device.vendor_id == vid && device.product_id == pid) return &device;
    }
    return nullptr;
}

constexpr SupportKind ClassifyDevice(std::uint16_t vid, std::uint16_t pid) noexcept {
    if (const auto* device = FindKnownDevice(vid, pid)) return device->support;
    return SupportKind::UnknownRevision;
}

} // namespace pc
