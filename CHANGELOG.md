# Changelog

## [2.0.0-beta.1] — 2026-12-10

The same remote on steroids, as a separate beta. **Not tested on a real remote yet:** it builds, and it passes its tests on a PC. The version that works is 1.0.0.

### Storage: Flipper Zero `.ir` files
- Profiles are `.ir` text files in `/infrared`, with folders, in the Flipper Zero format: Flipper-IRDB can be copied straight onto the card
- Learned signals are saved as raw timings (plus a comment with what IRremoteESP8266 recognized), so every remote replays, even after a reboot
- Files are read as a stream, so profiles with thousands of timings fit
- v1.0 `.db` profiles are no longer read

### Sending
- Parsed signals are rebuilt with the Flipper's bit layouts and timings: NEC, NECext, NEC42, NEC42ext, Samsung32, SIRC, SIRC15, SIRC20, Kaseikyo, RCA, Pioneer, RC5, RC5X and RC6 (with the toggle bit), plus raw
- Protocols it can't send show a message instead of sending something wrong

### Universal off
- New menu option: pick a folder (its sub-folders count too) and it sends the power-off code of every profile, one after another, until a button stops it
- Prefers codes that only turn off; falls back to the power toggle; never sends a power-on code
- Each different code goes out once, even when two files hold separate captures of it

### Loading Flipper-IRDB
- New script, `tools/load-irdb.ps1`: finds the card, downloads Flipper-IRDB, asks which categories you want and copies their `.ir` files. It never touches a file that's already on the card, and running it again finishes a copy that was cut short
- Works in Windows PowerShell 5.1 and PowerShell 7, with tests run by CI in both

### Fixed (known issues of v1.0)
- Adding a sub-profile wiped the profile's other sub-profiles (`FILE_WRITE` truncates on the ESP32)
- DELETE SUBPROFILE didn't delete anything
- Signals of unknown protocols were saved as a RAM pointer and broke after a reboot
- Battery stuck at 100 %: it's now read in millivolts and mapped with a LiPo curve
- Pressing UP on *ADD PROFILE* crashed the remote: the EDIT menu's list never set its page count
- Menu text overlapped while moving: lists erased the old text by drawing different text in black
- The page counter showed things like `2/1`
- *Free storage* showed the number of digits; now it's in MB
- Creating a profile with an existing name wiped it; now it's refused
- Opening a profile with no sub-profiles restarted the remote
- Holding a select button a bit too long was read again by the next screen: it could cancel a capture on its own
- Files with repeated names (the Flipper's universal remotes) always loaded and deleted the first one

### Changed
- Hold ▲ or ▼ in a list to jump a page at a time, up to either end
- Opening a folder no longer opens every file in it, so folders with hundreds of remotes list faster
- Deleting asks for confirmation (defaults to *Cancel*)
- BACK in the profile browser goes up one folder; after sending, BACK returns to the same folder
- The on-screen keyboard is now the [oled-virtual-keyboard](https://github.com/G4BY0/oled-virtual-keyboard) library
- The status bar refreshes every 250 ms instead of every 1 ms, which kept the I²C bus busy
- DIAGNOSTICS shows the firmware version
- The HELP QR opens the guide of the version the remote is running
- Libraries updated to their current versions
- Host tests for the storage, the encoders, universal off and the list navigation, run by CI on every pull request
- Credits: Gabriel Guereta Tadei, Melvin Schwartzbart and Joaquín Torres, by name
- CONTRIBUTING.md, issue forms and a pull request template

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
