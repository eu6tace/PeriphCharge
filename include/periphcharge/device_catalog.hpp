#pragma once
#include <cstdint>
#include <string_view>
namespace pc {
enum class ProtocolState : std::uint8_t { PassiveExperimental, DetectionOnly };
struct DeviceRevision {
    std::string_view family;
    std::string_view revision;
    std::uint16_t vid;
    std::uint16_t pid;
    ProtocolState state;
    std::string_view note;
};
[[nodiscard]] const DeviceRevision* find_device_revision(std::uint16_t vid, std::uint16_t pid) noexcept;
[[nodiscard]] constexpr std::string_view protocol_state_name(ProtocolState state) noexcept {
    switch (state) {
    case ProtocolState::PassiveExperimental: return "experimental passive input";
    case ProtocolState::DetectionOnly: return "detection only";
    }
    return "unknown";
}
}
