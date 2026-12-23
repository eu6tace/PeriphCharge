#include "periphcharge/device_catalog.hpp"
#include <cassert>

int main() {
    using pc::SupportKind;
    assert(pc::ClassifyDevice(0x1D57, 0xFA62) == SupportKind::PassiveBattery);
    assert(pc::ClassifyDevice(0x1D57, 0xFA56) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x0C45, 0x8009) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x0C45, 0x800A) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x0C45, 0x880D) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x0C45, 0xFDFD) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x046D, 0x0ADF) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x046D, 0x0ACB) == SupportKind::DetectionOnly);
    assert(pc::ClassifyDevice(0x1D57, 0xFFFF) == SupportKind::UnknownRevision);
    assert(pc::ClassifyDevice(0x0C45, 0x9999) == SupportKind::UnknownRevision);
}
