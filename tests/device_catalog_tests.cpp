#include "periphcharge/device_catalog.hpp"
#include <array>
#include <cassert>
int main() {
    using pc::ProtocolState;
    const auto* x6 = pc::find_device_revision(0x1D57, 0xFA62);
    assert(x6 && x6->state == ProtocolState::PassiveExperimental);
    const auto* wired = pc::find_device_revision(0x1D57, 0xFA56);
    assert(wired && wired->state == ProtocolState::DetectionOnly);
    for (const auto id : std::array<std::uint16_t, 4>{0x8009, 0x800A, 0x880D, 0xFDFD})
        assert(pc::find_device_revision(0x0C45, id)->state == ProtocolState::DetectionOnly);
    assert(pc::find_device_revision(0x046D, 0x0ADF));
    assert(pc::find_device_revision(0x046D, 0x0ACB));
    assert(pc::find_device_revision(0xFFFF, 0xFFFF) == nullptr);
}
