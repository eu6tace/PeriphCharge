# Changelog

All notable project work is recorded here in reverse chronological order. This file records verified repository changes; it does not mark hardware validation complete unless explicitly stated.

## 2026-12-27 — Phase 1: verify read-only transport integration tests

### Verified
- Named-pipe integration coverage exercises successful input delivery, pending-read timeout/cancellation followed by another read, server disconnect, and close/reopen on a fresh path.
- Disconnect classification includes ERROR_BROKEN_PIPE, ERROR_NO_DATA, and ERROR_PIPE_NOT_CONNECTED.
- Windows Actions run #109 passed Configure, Build, and Test on commit c6ec9ec97bae53492f594821bcd84e95ecffa3a7.
- Run: https://github.com/eu6tace/PeriphCharge/actions/runs/52095764386
- Job: build (161084849530); Configure, Build, Test all completed successfully.

### Remaining
- Named-pipe tests validate Win32 overlapped I/O behavior but do not prove compatibility with the physical Attack Shark X6 receiver.
- Physical X6 validation remains blocked until a Windows host and target receiver are available.
- Phase 1 remains IN PROGRESS; no later roadmap phase is started.

## 2026-12-27 — Phase 1: strict read-only HID transport

### Added
- Dedicated ReadOnlyHidInput Win32 component, opening paths with GENERIC_READ only and overlapped ReadFile.
- Timeout/cancellation handling and deterministic handle cleanup.
- Test coverage for closed-state behavior and invalid UTF-8 paths.
- Fixed Windows compile error in src/main.cpp.
- Fixed roadmap in docs/ROADMAP.md.

### Validation
- Earlier GitHub Actions runs #98 and #101 passed Windows Configure, Build, and Test on their respective commits.
- No physical X6 hardware validation.

## Earlier history

- Existing scaffold includes C++20/CMake, HID enumeration, X6 passive packet parser, device registry/state, low-battery hysteresis, tray shell integration, HKCU Run setting, and Windows CI.
- Existing AK820 Pro and G435 product IDs remain detection-only; no unsupported protocol is activated.
- BatteryHub GPL-3.0 source is not copied into this repository.
