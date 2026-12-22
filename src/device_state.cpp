#include "periphcharge/device_state.hpp"
#include <algorithm>
namespace pc {
BatteryState::BatteryState(std::uint8_t threshold, std::uint8_t hysteresis) noexcept
    : threshold_(std::min<std::uint8_t>(threshold, 100)),
      hysteresis_(std::min<std::uint8_t>(hysteresis, 100)) {}
bool BatteryState::update(std::uint8_t percent) noexcept {
    percent = std::min<std::uint8_t>(percent, 100);
    if (notified_ && percent >= static_cast<unsigned>(threshold_) + hysteresis_) notified_ = false;
    if (!notified_ && percent <= threshold_) { notified_ = true; return true; }
    return false;
}
std::string_view connection_state_name(ConnectionState state) noexcept {
    switch (state) {
    case ConnectionState::NotSeen: return "Not connected";
    case ConnectionState::Connected: return "Connected";
    case ConnectionState::Reading: return "Reading";
    case ConnectionState::Stale: return "Last reading is stale";
    case ConnectionState::Unsupported: return "Detected; protocol unsupported";
    }
    return "Unknown";
}
}
