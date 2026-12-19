#include "periphcharge/x6_driver.hpp"
#include <array>
#include <cassert>

int main() {
    pc::AttackSharkX6Driver driver;
    assert(driver.matches(0x1D57, 0xFA62, 2, 0x000A));
    assert(!driver.matches(0x1D57, 0xFA56, 2, 0x000A));
    const std::array<std::uint8_t, 5> good{0x03, 0x55, 0x40, 0x01, 87};
    const auto reading = driver.parse(good);
    assert(reading && reading->percent == 87);
    const std::array<std::uint8_t, 5> bad{0x03, 0x55, 0x40, 0x01, 101};
    assert(!driver.parse(bad));
    const std::array<std::uint8_t, 5> wrong{0x03, 0x55, 0x41, 0x01, 50};
    assert(!driver.parse(wrong));
}
