# PeriphCharge

A lightweight Windows tray application for monitoring wireless peripheral battery levels.

## Project status

The repository is an early scaffold, not yet a release-ready application. The X6 parser and read-only transport have automated tests; physical Attack Shark X6 validation is deferred until a Windows host and receiver are available. Device discovery tracks arrival, removal, reconnection, and changed HID paths; these state transitions are covered by deterministic tests. Windows CI results must be checked against the exact commit being evaluated.

## Safety model

- Passive drivers consume incoming HID input reports only.
- The passive API has no HID output or feature-report write operation.
- Active-query drivers, if ever added, must be separate, explicitly opt-in modules.
- Unknown hardware revisions are detection-only. Enumeration does not authorize protocol probing.
- Settings and telemetry remain local.

## Hardware identification catalog

The catalog identifies these USB IDs but does not imply battery support:

| Device | USB ID | Current status |
|---|---|---|
| Attack Shark X6 2.4 GHz receiver | `1D57:FA62`, interface 2, usage page `0x000A` | Experimental passive parser; hardware validation pending |
| Attack Shark X6 wired | `1D57:FA56` | Detection-only |
| AJAZZ AK820 Pro | `0C45:8009` | Detection-only |
| AJAZZ AK820 Pro | `0C45:800A` | Detection-only; revision/collection differences matter |
| AJAZZ AK820 Pro | `0C45:880D` | Detection-only |
| AJAZZ AK820 Pro receiver | `0C45:FDFD` | Detection-only |
| Logitech G435 receiver | `046D:0ADF` | Detection-only |
| Logitech G435 receiver | `046D:0ACB` | Detection-only |

No IDs above are treated as interchangeable. Catalog entries are identification metadata, not claims that battery telemetry is implemented.

## Build

Windows 10/11, C++20, CMake, and vcpkg are intended. Run the Windows Actions workflow for the exact commit before claiming a successful build. Physical-device validation is a separate requirement.

## Licensing

Project code: MIT. Third-party sources and license decisions are recorded in `THIRD_PARTY_NOTICES.md`. BatteryHub GPL-3.0 code has not been copied into this project.
