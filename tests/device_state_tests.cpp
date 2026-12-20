#include "periphcharge/device_state.hpp"
#include <cassert>
int main() {
    pc::BatteryState state(20, 5);
    assert(!state.update(40));
    assert(state.update(20));
    assert(!state.update(19));
    assert(!state.update(24));
    assert(!state.update(25));
    assert(state.update(20));
    assert(!state.update(101));
    assert(state.update(20));
    assert(pc::connection_state_name(pc::ConnectionState::Stale) == "Last reading is stale");
}
