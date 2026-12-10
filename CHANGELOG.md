# Changelog

## [Unreleased]

### Hardware: PCB rev B
- IR receiver routed to GPIO 15 (rev A routes it to 13 and needed a jumper)
- 22 Ω in series with the IR LED (R4, 0805) and 1 kΩ on the 2N3904 base (R5, 1206)
- Battery sensed from the battery itself through J4, with a 100 kΩ + 100 kΩ divider that's always on and a 100 nF filter; Q2 (BC546) and R3 removed
- The RIGHT button's track no longer touches the switch leg tied to the other side
- Charger status wire pads (CHRG/STDBY) removed
- GND pour keeps its clearance from the unused switch legs, and reaches the DevKit's GND pin
- ERC and DRC with 0 errors, 0 unconnected items and no differences between schematic and board
- Gerbers, drill file, schematic PDF, BOM, toner-transfer PDFs and 3D renders
- Rev A stays in `hardware/pcb`, as built

## [1.0.0] — 2023-11-23

The version we presented in 2023, published in 2026.

### Firmware
- Learns IR signals with a VS1838B receiver and IRremoteESP8266, and replays them with an IR LED
- Profiles (devices) and sub-profiles (buttons) stored on a microSD card
- On-screen keyboard to name profiles and sub-profiles
- Menus: PROFILES, EDIT, HELP (QR code), SHUTDOWN and DIAGNOSTICS
- Battery indicator, shutdown mode and emergency restart (hold BACK 5 s)

### Hardware
- KiCad PCB, 2 layers, 125.2 × 41.2 mm, etched at home
- NodeMCU-32S, 128×64 SH1106 OLED, 6 buttons, microSD module, 1S LiPo with USB-C charger and 5 V boost
- 3D-printed case and keycaps

### Published in 2026
- New repository with a clean history
- Libraries pinned in `platformio.ini` instead of copied into `lib/` (same versions; the sources are identical)
- Includes fixed for case-sensitive file systems, so it also builds on Linux, macOS and GitHub Actions
- MIT license headers in the sources; the HELP QR code now opens the online user guide
- Unused hard-coded Wi-Fi settings removed
- Added: schematic PDF, gerbers and drill file, BOM, 3D renders, photos, demo GIF, build guide, user guide and CI that builds the firmware

[1.0.0]: https://github.com/G4BY0/ir-databank/releases/tag/v1.0.0
