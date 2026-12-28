## 2026-12-28 — Phase 2: stable reconciliation correction

### Changed
- Fixed arrival-event classification in `DeviceStateStore::reconcile`: the previous implementation reset connected flags before processing the new snapshot, then interpreted every existing path as a reconnect. The new logic compares each path against the pre-reconciliation connected-path set, so unchanged enumeration no longer emits false arrival events.
- This is a state-transition correction only; no HID protocol or I/O behavior changed.

### Validation
- Windows CI run for commit `c796e3a9ad379df4ca7c35858ab2b584cd5492d9` is required before this correction is considered verified.
- Previous run #124 built successfully but failed 1 of 5 tests: `device_state_tests`, assertion at line 30 (stable enumeration unexpectedly emitted changes).

# Changelog

All notable project work is recorded here in reverse chronological order. This file records verified repository changes; it does not mark hardware validation complete unless explicitly stated.

## 2026-12-27 — Phase 2: device catalog and lifecycle state

### Added
- Centralized monitored vendor-family classification for 1D57, 0C45, and 046D.
- Unknown product IDs in monitored vendor families remain catalog-visible but detection-only.
- DeviceStateStore reconciliation now reports arrival/removal transitions, deduplicates repeated HID collection rows by exact device path, and preserves last readings across disconnect/reconnect.
- A changed HID path is represented explicitly as removal of the old path plus arrival of the new path; no unsafe identity merge is attempted without a stable serial/container identity.
- Expanded lifecycle tests cover initial discovery, stable enumeration, duplicate rows, removal, same-path reconnect, changed-path re-enumeration, stale readings, and rejection of updates while disconnected.
- The Win32 monitor now uses the centralized monitored-vendor predicate.

### Validation
- Previous baseline Windows Actions #112 passed Configure, Build, and Test on commit a99eaa2320b06cb992743217a391ad662bade5d0: https://github.com/eu6tace/PeriphCharge/actions/runs/52096620531
- CI for this Phase 2 change set is pending; do not mark the new tests verified until it completes.
- Physical HID arrival/removal and Attack Shark X6 validation are deferred until the user returns to a Windows host with the device.

### Scope boundary
- No additional HID protocols were enabled.
- AK820 Pro, Logitech G435, wired X6, and unknown PIDs remain detection-only.
- No HID output or Feature Reports are sent.

## 2026-12-27 — Phase 1: verify read-only transport integration tests

### Verified
- Named-pipe integration coverage exercises successful input delivery, pending-read timeout/cancellation followed by another read, server disconnect, and close/reopen on a fresh path.
- Disconnect classification includes ERROR_BROKEN_PIPE, ERROR_NO_DATA, and ERROR_PIPE_NOT_CONNECTED.
- Windows Actions run #109 passed Configure, Build, and Test on commit c6ec9ec97bae53492f594821bcd84e95ecffa3a7.
- Run: https://github.com/eu6tace/PeriphCharge/actions/runs/52095764386
- Job: build (161084849530); Configure, Build, Test all completed successfully.

### Remaining
- Named-pipe tests validate Win32 overlapped I/O behavior but do not prove compatibility with the physical Attack Shark X6 receiver.
- Physical X6 validation is deferred until a Windows host and target receiver are available.
- User explicitly authorized proceeding with software work in Phase 2 while this hardware validation remains open.

## 2026-12-27 — Phase 1: strict read-only HID transport

### Added
- Dedicated ReadOnlyHidInput Win32 component, opening paths with GENERIC_READ only and overlapped ReadFile.
- Timeout/cancellation handling and deterministic handle cleanup.
- Test coverage for closed-state behavior and invalid UTF-8 paths.
- Fixed Windows compile error in src/main.cpp.

### Validation
- Earlier GitHub Actions runs #98 and #101 passed Windows Configure, Build, and Test on their respective commits.
- No physical X6 hardware validation.

## Earlier history

- Existing scaffold includes C++20/CMake, vcpkg manifest, HID enumeration, X6 passive packet parser, device registry/state, low-battery hysteresis, tray shell integration, HKCU Run setting, and Windows CI.
- Existing AK820 Pro and G435 product IDs remain detection-only; no unsupported protocol is activated.
- BatteryHub GPL-3.0 source is not copied into this repository.
