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

    store.reconcile({x6, wired});
    auto views = store.snapshot(1000);
    CHECK(views.size() == 2);
    CHECK(views[0].connected && views[0].reading_state == ReadingState::NoReading);
    CHECK(views[1].connected && views[1].reading_state == ReadingState::NoReading);

    CHECK(store.update_reading("hid#x6", BatteryReading{87, false}, 2000));
    CHECK(!store.update_reading("hid#missing", BatteryReading{50, false}, 2000));
    CHECK(!store.update_reading("hid#x6", BatteryReading{101, false}, 2000));

    views = store.snapshot(122000);
    CHECK(views[0].reading_state == ReadingState::Fresh); // exactly 120 seconds
    views = store.snapshot(122001);
    CHECK(views[0].reading_state == ReadingState::Stale);
    CHECK(views[0].battery && views[0].battery->percent == 87);

    // Re-enumeration preserves the last report for a still-present path.
    store.reconcile({x6});
    views = store.snapshot(3000);
    CHECK(views.size() == 2);
    CHECK(views[0].connected && views[0].battery && views[0].battery->percent == 87);
    CHECK(!views[1].connected && views[1].reading_state == ReadingState::Disconnected);
    CHECK(!store.update_reading("hid#wired", BatteryReading{25, false}, 4000));
}
