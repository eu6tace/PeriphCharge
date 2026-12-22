# Hardware and protocol evidence

This file separates USB identification from verified battery support. A VID:PID match is never permission to send a command.

## Attack Shark X6

| VID:PID | Role | Current policy |
|---|---|---|
| `1D57:FA62` | X6 2.4 GHz receiver | Passive input parser only; exact collection match: interface 2, usage page `0x000A`; report prefix `03 55 40 01`, byte 4 is percentage 0–100 |
| `1D57:FA56` | X6 wired | Detection-only; wired mode does not provide the receiver's battery broadcast |

The passive X6 packet layout is documented by the MIT Attack Shark Battery Tray project. It waits for the receiver's input report and does not issue a battery query. See [Attack Shark Battery Tray](https://github.com/subok911/attack-shark-battery-tray).

The current implementation intentionally treats only the exact X6 receiver tuple as a battery driver. It does not apply generic Xenta parsing to other 1D57 products.

## AJAZZ AK820 Pro

| VID:PID | Evidence | Current policy |
|---|---|---|
| `0C45:8009` | Tested wired AK820 Pro configuration collection on usage page `0xFF13`; battery/protocol references use feature/control exchanges | Detection-only in PeriphCharge |
| `0C45:FDFD` | 2.4 GHz receiver; distinct output/input command channel on vendor usage page (not the wired feature path) | Detection-only |
| `0C45:800A` | Conflicting reports: some boards lack `0xFF13`, while independent tooling reports a live board exposing `0xFF13` on interface 3; profile depends on board/firmware | Detection-only until collection/profile is verified |
| `0C45:880D` | Later generation with different collection layout and command set; not a drop-in 8009 variant | Detection-only |

Sources:
- [AJAZZ AK820 Pro Driver protocol notes](https://github.com/igordev96/AJAZZ-AK820-Pro-Driver/blob/main/docs/01-protocol.md) describe 8009 and FDFD and document why 800A/880D are not assumed compatible.
- [Hardware test notes](https://github.com/igordev96/AJAZZ-AK820-Pro-Driver/blob/main/docs/02-hardware-tests.md) include reports from 800A and 880D boards that do not expose the expected FF13 collection.
- [Independent AK820 protocol research](https://github.com/wsclx/ak820pro-modder/blob/main/docs/PROTOCOL.md) documents multiple firmware profiles, including a live `800A` board exposing `0xFF13`; protocol selection must be based on collection/profile, not PID alone.
- [kabelklaus/ajazz-ak820-pro](https://github.com/kabelklaus/ajazz-ak820-pro) also reports `8009` and `800A` with a feature-report control collection, showing that the `800A` PID alone cannot prove incompatibility.

No AK820 Pro battery implementation is enabled. `8009` protocol evidence describes feature-report command exchanges; `FDFD` uses a distinct wireless transport. Evidence for `800A` conflicts across boards, and `880D` has reported collections without the known `FF13` mailbox. PeriphCharge therefore remains detection-only until a revision-specific descriptor/profile and safe battery read are independently confirmed. Any future active query must be a separate driver, disabled by default, with explicit user consent and a documented command/side-effect review.

## Logitech G435

| VID:PID | Evidence | Current policy |
|---|---|---|
| `046D:0ADF` | Newer dongle; 64-byte vendor reports with CRC-16; MIT reference implementation reports that reads do not interrupt audio, but this revision was not hardware-tested by that project | Detection-only |
| `046D:0ACB` | Older HDT647 dongle; battery query requires entering its bootloader transport and can interrupt audio/microphone for about 0.6 seconds | Detection-only |

Sources:
- [g435-tray / deddroid](https://github.com/deddroid/logitech-g435-battery) lists both dongles separately, marks 0ACB tested and 0ADF untested, and documents the audio interruption on 0ACB.
- [Wireless Device Battery Monitor (Rust)](https://github.com/ferloom/Wireless-Device-Battery-Monitor) describes the 0ADF and 0ACB query methods and the voltage-based percentage estimate.

Neither revision is passive in the current evidence. The 0ACB method has a user-visible audio side effect and must never run as an automatic background poll. 0ADF is also not added until its command path and protocol are reviewed independently.

## License handling

No source code from the projects above is copied into PeriphCharge. The cited Attack Shark and G435 projects are MIT; if code is reused later, preserve their license and attribution notices. BatteryHub's original C++ project is GPL-3.0 and is not copied into this repository. Any future reuse of GPL code requires an explicit license decision before merging.
