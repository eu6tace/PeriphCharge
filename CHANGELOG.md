# Changelog

All notable project work is recorded here in reverse chronological order. This file records verified repository changes; it does not mark hardware validation complete unless explicitly stated.

## 2026-12-27 — Phase 1: Win32 read-only transport integration tests

### Added
- Named-pipe integration coverage for the Win32 read-only transport: successful data delivery, pending-read timeout/cancellation, server disconnect, and close/reopen on a fresh path.
- Explicit classification of ERROR_BROKEN_PIPE, ERROR_NO_DATA, and ERROR_PIPE_NOT_CONNECTED as disconnect conditions.

### Validation
- Windows CI run for this commit: pending at commit time.
- Previous baseline: Actions #98 and #101 passed Configure, Build, and Test before the expanded integration cases.
- Physical Attack Shark X6 validation: not performed; no target Windows device session is available.

## 2026-12-27 — Phase 1: strict read-only HID transport

### Added
- Dedicated ReadOnlyHidInput Win32 component, opening paths with GENERIC_READ only and overlapped ReadFile.
- Timeout/cancellation handling and deterministic handle cleanup.
- Test coverage for closed-state behavior and invalid UTF-8 paths.
- Fixed Windows compile error in src/main.cpp.
- Fixed roadmap in docs/ROADMAP.md.

### Validation
- GitHub Actions #98 and #101: Windows Configure, Build, and Test passed on the respective commits.
- No physical X6 hardware validation.

## Earlier history

- Existing scaffold includes C++20/CMake, HID enumeration, X6 passive packet parser, device registry/state, low-battery hysteresis, tray shell integration, HKCU Run setting, and Windows CI.
- Existing AK820 Pro and G435 product IDs remain detection-only; no unsupported protocol is activated.
- BatteryHub GPL-3.0 source is not copied into this repository.
