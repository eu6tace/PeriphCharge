#include "periphcharge/device_catalog.hpp"
#include <array>
namespace pc {
namespace {
constexpr std::array kRevisions{
    DeviceRevision{"Attack Shark X6", "2.4 GHz receiver FA62", 0x1D57, 0xFA62, ProtocolState::PassiveExperimental, "interface 2 / usage page 0x000A"},
    DeviceRevision{"Attack Shark X6", "wired FA56", 0x1D57, 0xFA56, ProtocolState::DetectionOnly, "wired variant; no battery protocol"},
    DeviceRevision{"AJAZZ AK820 Pro", "USB ID 8009", 0x0C45, 0x8009, ProtocolState::DetectionOnly, "protocol not enabled: active feature/control exchange"},
    DeviceRevision{"AJAZZ AK820 Pro", "USB ID 800A", 0x0C45, 0x800A, ProtocolState::DetectionOnly, "collection/profile varies by board; detection-only pending profile verification"},
    DeviceRevision{"AJAZZ AK820 Pro", "USB ID 880D", 0x0C45, 0x880D, ProtocolState::DetectionOnly, "later generation; protocol not enabled"},
    DeviceRevision{"AJAZZ AK820 Pro", "USB ID FDFD", 0x0C45, 0xFDFD, ProtocolState::DetectionOnly, "2.4 GHz receiver uses a separate active command channel"},
    DeviceRevision{"Logitech G435", "new receiver 0ADF", 0x046D, 0x0ADF, ProtocolState::DetectionOnly, "active CRC-16 vendor query; implementation not enabled"},
    DeviceRevision{"Logitech G435", "legacy receiver 0ACB", 0x046D, 0x0ACB, ProtocolState::DetectionOnly, "active bootloader query can interrupt audio"},
};
}
const DeviceRevision* find_device_revision(std::uint16_t vid, std::uint16_t pid) noexcept {
    for (const auto& revision : kRevisions) if (revision.vid == vid && revision.pid == pid) return &revision;
    return nullptr;
}
}
