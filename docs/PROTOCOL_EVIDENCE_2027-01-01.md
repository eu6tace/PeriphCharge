# Protocol evidence update — 2027-01-01

This note records public-source evidence reviewed on 2027-01-01. It does not enable any new driver.

## Attack Shark X6

- The public X6 reverse-engineering document identifies the tested receiver as `1D57:FA60`, interface 2, interrupt endpoint `0x83`, report ID `0x03`; the battery byte is described as `byte[4] * 10 = %`.
- This is not the requested `1D57:FA62`. It does not validate the `FA62` tuple or the requested `03 55 40 01 + percentage` frame.
- Keep `1D57:FA62`, interface 2, usage page `0x000A` as the only experimental X6 passive match in this project, with strict bounds/percentage validation and no writes. Hardware validation remains open.
- `1D57:FA56` remains wired/detect-only.

Source: https://github.com/blak0p/attack-shark-linux/blob/main/docs/protocol-x6.md

## AJAZZ AK820 Pro — revision-specific evidence

- Public stock-firmware notes list `0C45:8009` and `0C45:800A` with an FF13 feature-report configuration collection and an FF68 output-report screen collection on the documented profile. These are command/output channels, not passive battery reports.
- Other public hardware reports show that some `800A` units expose FF13/FF68 while another browser-driver report describes an `800A` layout without FF13. Therefore PID alone is insufficient: preserve exact interface/usage/report-descriptor profiles and do not infer one revision's transport from another.
- `0C45:880D` reports a distinct FF70/FF68/FF67 layout; the FF70 payload is not decoded in the cited report. It must remain detect-only.
- `0C45:FDFD` is documented as a 2.4 GHz receiver with an FF60 input/output collection. This establishes a distinct transport, not a passive battery report. Keep it detect-only.
- No active feature/output command is permitted through the passive API.

Sources:
- https://github.com/deddroid/ak820-rs/blob/main/docs/PROTOCOL.md
- https://github.com/igordev96/AJAZZ-AK820-Pro-Driver/blob/main/docs/01-protocol.md
- https://github.com/wsclx/ak820pro-modder/blob/main/docs/PROTOCOL.md

## Logitech G435 — revision-specific evidence

- `046D:0ACB` is identified as the G435 receiver. Public protocol documentation describes a bootloader-mediated battery query; it can interrupt audio/microphone for approximately 0.6 seconds and may require mode handling. It is not passive.
- `046D:0ADF` is a separate newer receiver protocol. Public MIT implementations describe CRC-framed voltage reads and report that the read does not interrupt audio. This remains an active query, not passive telemetry.
- Keep both PIDs detect-only in the default application. If ever implemented, each must have its own opt-in active driver, disabled by default, with no shared PID aliasing and explicit voltage-estimate/staleness warnings.
- Do not copy GPL-3.0 BatteryHub code.

Sources:
- https://github.com/deddroid/logitech-g435-battery
- https://batteryhub.dev/devices-list
- https://github.com/pwr-Solaar/Solaar/issues/2227

## Implementation boundary

The passive driver API may enumerate and read incoming reports only. It must not expose output reports, feature reports, mode switching, protocol negotiation, or generic write handles. Unknown IDs and unverified interface profiles are listed as detection-only and are never probed with commands.
