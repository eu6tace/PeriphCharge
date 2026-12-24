#include "periphcharge/device_registry.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ':' << __LINE__ << '\n'; \
    std::exit(1); \
} } while (false)

int main() {
    using namespace pc;
    CHECK(kKnownDevices.size() == 8);
    const auto* x6 = findKnownDevice(0x1D57, 0xFA62);
    CHECK(x6 && x6->state == SupportState::Experimental);
    CHECK(x6->interface_number == 2 && x6->usage_page == 0x000A);
    const auto* wired = findKnownDevice(0x1D57, 0xFA56);
    CHECK(wired && wired->state == SupportState::DetectOnly);
    CHECK(wired->interface_number == -1);
    CHECK(findKnownDevice(0x0C45, 0x8009));
    CHECK(findKnownDevice(0x0C45, 0x800A));
    CHECK(findKnownDevice(0x0C45, 0x880D));
    CHECK(findKnownDevice(0x0C45, 0xFDFD));
    CHECK(findKnownDevice(0x046D, 0x0ADF));
    CHECK(findKnownDevice(0x046D, 0x0ACB));
    CHECK(findKnownDevice(0xFFFF, 0xFFFF) == nullptr);
}
