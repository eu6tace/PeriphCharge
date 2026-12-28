#include "periphcharge/device_state.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ':' << __LINE__ << '\n'; \
    std::exit(1); \
} } while (false)

int main() {
    using namespace pc;
    DeviceStateStore store;
    const DiscoveredDevice x6{"hid#x6", "Attack Shark X6", 0x1D57, 0xFA62, 2, 0x000A};
    const DiscoveredDevice wired{"hid#wired", "Attack Shark X6 wired", 0x1D57, 0xFA56, 1, 0x0001};
    const DiscoveredDevice duplicateX6{"hid#x6", "duplicate collection row", 0x1D57, 0xFA62, 3, 0x0001};

    // Initial enumeration: duplicate HID collection rows collapse to one path entry.
    auto changes = store.reconcile({x6, wired, duplicateX6, DiscoveredDevice{}});
    CHECK(changes.arrived.size() == 2);
    CHECK(changes.removed.empty());
    auto views = store.snapshot(1000);
    CHECK(views.size() == 2);
    CHECK(views[0].connected && views[0].reading_state == ReadingState::NoReading);
    CHECK(views[1].connected && views[1].reading_state == ReadingState::NoReading);

    // Stable enumeration must not emit spurious arrival/removal events.
    changes = store.reconcile({x6, wired});
    CHECK(changes.arrived.empty() && changes.removed.empty());

    CHECK(store.update_reading("hid#x6", BatteryReading{87, false}, 2000));
    CHECK(store.update_reading("hid#wired", BatteryReading{64, false}, 2100));
    CHECK(!store.update_reading("hid#missing", BatteryReading{50, false}, 2000));
    CHECK(!store.update_reading("hid#x6", BatteryReading{101, false}, 2000));

    views = store.snapshot(122000);
    CHECK(views[0].reading_state == ReadingState::Fresh); // exactly 120 seconds
    views = store.snapshot(122001);
    CHECK(views[0].reading_state == ReadingState::Stale);
    CHECK(views[0].battery && views[0].battery->percent == 87);

    // Removal is surfaced once; stale readings are retained but disconnected devices reject updates.
    changes = store.reconcile({x6});
    CHECK(changes.arrived.empty());
    CHECK(changes.removed.size() == 1 && changes.removed[0].path == "hid#wired");
    views = store.snapshot(130000);
    CHECK(views.size() == 2);
    CHECK(views[0].connected && views[0].battery && views[0].battery->percent == 87);
    CHECK(!views[1].connected && views[1].reading_state == ReadingState::Disconnected);
    CHECK(views[1].battery && views[1].battery->percent == 64);
    CHECK(!store.update_reading("hid#wired", BatteryReading{25, false}, 140000));

    // Reconnect on the same path restores the existing entry and preserves its last reading.
    changes = store.reconcile({x6, wired});
    CHECK(changes.arrived.size() == 1 && changes.arrived[0].path == "hid#wired");
    CHECK(changes.removed.empty());
    views = store.snapshot(140001);
    CHECK(views[1].connected && views[1].battery && views[1].battery->percent == 64);
    CHECK(views[1].reading_state == ReadingState::Stale);

    // A changed HID path is represented as removal + arrival, never silently merged.
    auto replacement = x6;
    replacement.path = "hid#x6-reenumerated";
    changes = store.reconcile({replacement, wired});
    CHECK(changes.arrived.size() == 1 && changes.arrived[0].path == "hid#x6-reenumerated");
    CHECK(changes.removed.size() == 1 && changes.removed[0].path == "hid#x6");
    views = store.snapshot(150000);
    CHECK(views.size() == 3);
    CHECK(!views[0].connected && views[0].reading_state == ReadingState::Disconnected);
    CHECK(views[2].connected && views[2].reading_state == ReadingState::NoReading);
}
