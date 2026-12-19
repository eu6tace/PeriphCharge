# PeriphCharge

A lightweight Windows tray application for monitoring wireless peripheral battery levels.

## Status

Early scaffold. The Attack Shark X6 passive packet parser has unit tests; Windows build and physical-device validation are not yet confirmed.

## Safety model

- Passive drivers may only consume incoming HID reports.
- No HID writes, feature-report writes, or mode switching in the passive API.
- Unknown hardware revisions are detection-only until their protocol is verified.
- Settings and telemetry remain local; no cloud service is required.

## Initial support matrix

| Device | USB ID | Status |
|---|---|---|
| Attack Shark X6 receiver | `1D57:FA62`, interface 2, usage page `0x000A` | Experimental passive parser; hardware validation pending |
| Attack Shark wired | `1D57:FA56` | Detection-only |
| AJAZZ AK820 Pro | Multiple reported IDs | Detection-only pending protocol/revision verification |
| Logitech G435 | `046D:0ADF`, `046D:0ACB` | Detection-only pending safe protocol verification |

## Build

Windows 10/11, C++20, CMake, and vcpkg are intended. See `CMakeLists.txt` and `vcpkg.json`. CI is a preliminary workflow, not evidence of a successful Windows build yet.

## License

Project code: MIT. Third-party components and protocol references are documented in `THIRD_PARTY_NOTICES.md`.