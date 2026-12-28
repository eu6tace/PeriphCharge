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

## Public protocol research notes — 2026-12-28

These notes refine the detection-only boundary; they do not enable any new driver.

### Attack Shark X6

- The project target remains the user-specified `1D57:FA62`, interface 2, usage page `0x000A`, with the passive frame prefix `03 55 40 01` and percentage byte. No public source located in this research run independently confirmed that exact `FA62` tuple.
- Public Xenta-family material documents passive battery broadcasts on `1D57:FA60` (and some other model-specific IDs), not `FA62`. Do not silently substitute `FA60` for `FA62`; retain the exact configured tuple and mark physical validation open.
- `1D57:FA56` remains detect-only.

### AJAZZ AK820 Pro

- `0C45:8009` has public protocol documentation for a vendor-specific configuration collection (`0xFF13`) and screen output collection (`0xFF68`). That is an active configuration protocol, not evidence of passive battery input telemetry.
- `0C45:800A` and `0C45:880D` are documented as newer/different layouts without the older `0xFF13` configuration collection in reported interface captures. The 880D report explicitly says its protocol is not decoded.
- `0C45:FDFD` is identified in public protocol notes as a 2.4 GHz receiver, but battery support and a safe passive report have not been independently established here.
- Keep all four IDs separate and detect-only. No feature/output report is permitted in the passive driver.

### Logitech G435

- `046D:0ACB` is confirmed as a G435 HID identity in public Linux device reports. Public BatteryHub documentation describes its battery read as bootloader-mode interaction that can pause audio, so it is not suitable for the passive API.
- `046D:0ADF` has a separately documented newer receiver protocol in public MIT implementations; public device summaries describe CRC-framed voltage reads. This is still an active-query path, not a passive input-report confirmation.
- Keep `0ADF` and `0ACB` separate and detect-only. Any future query driver must be a distinct opt-in component, OFF by default, with explicit audio interruption / timing / stale-value warnings as applicable. Do not copy GPL-3.0 BatteryHub code.

Sources reviewed: [AK820 protocol notes](https://github.com/deddroid/ak820-rs/blob/main/docs/PROTOCOL.md), [AK820 newer-revision hardware notes](https://github.com/igordev96/AJAZZ-AK820-Pro-Driver/blob/main/docs/02-hardware-tests.md), [G435 receiver observations](https://github.com/pwr-Solaar/Solaar/issues/2227), [BatteryHub device notes](https://batteryhub.dev/devices-list), and [Xenta passive report notes](https://github.com/daeoxide/attackshark-battery-windows).
