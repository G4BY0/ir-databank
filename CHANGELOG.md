# Changelog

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
