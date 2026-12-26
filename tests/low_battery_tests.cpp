#include "periphcharge/low_battery.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ':' << __LINE__ << '\\n'; \
    std::exit(1); \
} } while (false)

int main() {
    pc::LowBatteryPolicy policy;
    CHECK(policy.observe("x6-a", 20));
    CHECK(!policy.observe("x6-a", 19));
    CHECK(!policy.observe("x6-a", 24));
    CHECK(!policy.observe("x6-a", 25));
    CHECK(policy.observe("x6-a", 20));

    // Hysteresis state is independent for each physical HID path.
    CHECK(policy.observe("x6-b", 10));
    CHECK(!policy.observe("x6-b", 15));
    CHECK(!policy.observe("x6-b", 26));
    CHECK(policy.observe("x6-b", 20));

    CHECK(!policy.observe("x6-c", 101));
    CHECK(!policy.observe("x6-c", 0, 101));
}
