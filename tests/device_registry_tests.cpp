#include "periphcharge/device_registry.hpp"
#include <cassert>

int main() {
    using namespace pc;
    assert(kKnownDevices.size() == 8);
    const auto* x6 = findKnownDevice(0x1D57, 0xFA62);
    assert(x6 && x6->state == SupportState::Experimental);
    assert(x6->interface_number == 2 && x6->usage_page == 0x000A);
    const auto* wired = findKnownDevice(0x1D57, 0xFA56);
    assert(wired && wired->state == SupportState::DetectOnly);
    assert(wired->interface_number == -1);
    assert(findKnownDevice(0x0C45, 0x8009));
    assert(findKnownDevice(0x0C45, 0x800A));
    assert(findKnownDevice(0x0C45, 0x880D));
    assert(findKnownDevice(0x0C45, 0xFDFD));
    assert(findKnownDevice(0x046D, 0x0ADF));
    assert(findKnownDevice(0x046D, 0x0ACB));
    assert(findKnownDevice(0xFFFF, 0xFFFF) == nullptr);
}
