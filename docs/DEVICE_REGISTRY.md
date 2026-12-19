# Device registry

This registry separates USB identification from verified battery support. A VID/PID match alone never means battery telemetry is supported.

| Device | VID:PID | Interface / usage | State | Notes |
|---|---|---|---|---|
| Attack Shark X6 2.4 GHz receiver | 1D57:FA62 | interface 2 / usage page 0x000A | experimental parser | Passive input-report parser; hardware validation required |
| Attack Shark X6 wired | 1D57:FA56 | any | detect-only | No battery telemetry claimed |
| AJAZZ AK820 Pro | 0C45:8009 | revision-specific | detect-only | Protocol and passive safety not verified |
| AJAZZ AK820 Pro | 0C45:800A | revision-specific | detect-only | Protocol and passive safety not verified |
| AJAZZ AK820 Pro | 0C45:880D | revision-specific | detect-only | Protocol and passive safety not verified |
| AJAZZ AK820 Pro | 0C45:FDFD | revision-specific | detect-only | Protocol and passive safety not verified |
| Logitech G435 receiver | 046D:0ADF | revision-specific | detect-only | Known implementations may require mode switching / active requests |
| Logitech G435 receiver | 046D:0ACB | revision-specific | detect-only | Passive battery protocol not verified |

## State meanings

- **verified** — protocol confirmed on physical hardware and regression-tested.
- **experimental** — parser/protocol evidence exists, but physical validation is outstanding.
- **detect-only** — device can be identified, but no battery value is exposed.
- **unknown** — newly encountered hardware; show its USB identity without probing or sending commands.

Do not merge hardware revisions based only on product names. Record VID, PID, interface number, usage page, usage, manufacturer/product strings, and report descriptor evidence before adding a driver.

The passive driver API must remain read-only. Drivers that need feature reports, output reports, mode changes, or protocol negotiation belong in a separate explicitly opt-in active-driver capability and are out of scope for the default monitor.
