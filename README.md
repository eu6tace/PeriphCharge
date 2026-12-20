# PeriphCharge

A small Windows 10/11 x64 tray application for local monitoring of wireless peripheral battery levels.

## Current implementation

- C++20 / Win32 tray process using HIDAPI.
- Passive Attack Shark X6 receiver driver: `1D57:FA62`, interface `2`, usage page `0x000A`; consumes only incoming reports matching `03 55 40 01 <percent>`.
- Safe device enumeration for known hardware IDs. `1D57:FA56` is detected as wired/detection-only.
- Known AJAZZ AK820 Pro IDs (`0C45:8009`, `800A`, `880D`, `FDFD`) and Logitech G435 IDs (`046D:0ADF`, `0ACB`) are listed independently and remain detection-only.
- Tray status, sign-in autostart toggle (HKCU Run), local registry settings for low-battery threshold and hysteresis, and low-battery balloon notification.
- Re-enumeration for reconnect/device changes; stale battery readings are marked after 120 seconds without a valid passive report.
- Portable ZIP and Inno Setup installer are built by Windows Actions.

## Important protocol boundary

The passive driver API has no HID write or feature-report methods. No active query, output report, feature report, or mode switch is sent to any device. In particular, IDs are not treated as interchangeable. Some public references for AK820 Pro and G435 require active control exchanges; these are intentionally not implemented in the passive path. Unknown IDs are not probed.

A passive-only application cannot force a device to publish a fresh battery value every 60 seconds. The 60-second target is therefore a freshness expectation, not a polling command. The UI marks a reading stale after 120 seconds rather than sending an active query.

## Build

Windows x64:

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release
```

The portable build uses the static vcpkg triplet. CI creates a portable ZIP and an Inno Setup installer.

## Validation status

Portable core tests can run on non-Windows hosts. The Win32 tray executable, Windows packaging, and physical-device behavior require Windows CI and real hardware validation. No hardware test is implied by a successful parser test.

## Licensing

PeriphCharge-authored code is MIT. HIDAPI is BSD-3-Clause. Third-party protocol references are listed in `THIRD_PARTY_NOTICES.md`. BatteryHub is GPL-3.0 and no BatteryHub source is copied into this repository.
