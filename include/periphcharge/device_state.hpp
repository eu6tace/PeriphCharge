#pragma once
#include <cstdint>
#include <string_view>
namespace pc {
enum class ConnectionState { NotSeen, Connected, Reading, Stale, Unsupported };
class BatteryState {
public:
    explicit BatteryState(std::uint8_t low_threshold = 20, std::uint8_t hysteresis = 5) noexcept;
    [[nodiscard]] bool update(std::uint8_t percent) noexcept;
    [[nodiscard]] bool notified() const noexcept { return notified_; }
private:
    std::uint8_t threshold_;
    std::uint8_t hysteresis_;
    bool notified_{false};
};
[[nodiscard]] std::string_view connection_state_name(ConnectionState state) noexcept;
}
