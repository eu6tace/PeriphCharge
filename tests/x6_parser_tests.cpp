#include "periphcharge/x6_driver.hpp"

#include <array>
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ':' << __LINE__ << '\n'; \
    std::exit(1); \
} } while (false)

int main() {
    pc::AttackSharkX6Driver driver;
    CHECK(driver.matches(0x1D57, 0xFA62, 2, 0x000A));
    CHECK(!driver.matches(0x1D57, 0xFA62, 1, 0x000A));
    CHECK(!driver.matches(0x1D57, 0xFA62, 2, 0x0001));
    CHECK(!driver.matches(0x1D57, 0xFA56, 2, 0x000A));

    const std::array<std::uint8_t, 5> good{0x03, 0x55, 0x40, 0x01, 87};
    const auto reading = driver.parse(good);
    CHECK(reading && reading->percent == 87);

    const std::array<std::uint8_t, 5> zero{0x03, 0x55, 0x40, 0x01, 0};
    CHECK(driver.parse(zero) && driver.parse(zero)->percent == 0);

    const std::array<std::uint8_t, 5> bad{0x03, 0x55, 0x40, 0x01, 101};
    CHECK(!driver.parse(bad));
    const std::array<std::uint8_t, 5> wrong{0x03, 0x55, 0x41, 0x01, 50};
    CHECK(!driver.parse(wrong));
    const std::array<std::uint8_t, 4> short_report{0x03, 0x55, 0x40, 0x01};
    CHECK(!driver.parse(short_report));
}
