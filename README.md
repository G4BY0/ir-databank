<div align="center">

<img src="docs/img/demo.gif" alt="Learning a signal from a remote, naming it and firing it at an air conditioner" height="440">
&nbsp;
<img src="docs/img/device.jpg" alt="The finished remote: OLED screen, D-pad and back button in a white 3D-printed case" height="440">

# IR DATABANK

**A universal infrared remote that learns your remotes and keeps them organized on a microSD card.**

ESP32 · 128×64 OLED · 6 buttons · microSD · LiPo + USB-C · KiCad PCB · 3D-printed case

By [Gabriel Guereta Tadei](https://github.com/G4BY0), [Melvin Schwartzbart](https://github.com/melvinsch) and [Joaquín Torres](https://github.com/joaquintorress)

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-f5822a?logo=platformio&logoColor=white)](https://platformio.org/)
[![Arduino](https://img.shields.io/badge/framework-Arduino-00979D?logo=arduino&logoColor=white)](https://github.com/espressif/arduino-esp32)
[![KiCad](https://img.shields.io/badge/PCB-KiCad-314cb0?logo=kicad&logoColor=white)](hardware/pcb)
[![Build](https://github.com/G4BY0/ir-databank/actions/workflows/build.yml/badge.svg)](https://github.com/G4BY0/ir-databank/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/G4BY0/ir-databank)](https://github.com/G4BY0/ir-databank/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow.svg)](LICENSE)
![Made in Argentina](https://img.shields.io/badge/made%20in-Argentina-74acdf)

</div>

---

## Contents

- [The project](#the-project)
- [Versions](#versions)
- [Features](#features)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Firmware](#firmware)
- [Flashing](#flashing)
- [Usage](#usage)
- [microSD card](#microsd-card)
- [Known issues](#known-issues)
- [Repository layout](#repository-layout)
- [Roadmap](#roadmap)
- [Contributing](#contributing)
- [Authors and credits](#authors-and-credits)

---

## The project

One remote for the whole room. Point any remote at it, press a button on the original, and the signal is stored with a name you type on the device. Signals are grouped like a bank:

- a **profile** is a device: `LG TV`, `Air conditioner`, `Projector`…
- a **sub-profile** is one button of that device: `Power`, `Vol +`, `24 °C cool`…

Everything lives on a **microSD card**, so the bank grows as big as the card. It's what a Flipper Zero does with infrared, in a remote you can build yourself for a fraction of the price, and built to be a remote first.

It started in 2023 as our final-year electronics project in high school (6th year): our own firmware, a PCB we designed in KiCad and etched by hand, and a 3D-printed case. This repository is the complete project, published as it was presented: firmware, schematic, PCB, gerbers, 3D models and documentation.

<table>
  <tr>
    <td align="center"><img src="docs/img/pcb-3d.png" alt="3D render of the PCB from KiCad" width="420"></td>
    <td align="center"><img src="docs/img/pcb-etched-front.jpg" alt="The real home-etched PCB" width="220"></td>
  </tr>
  <tr>
    <td align="center"><sub>The PCB in KiCad</sub></td>
    <td align="center"><sub>…and the real one, etched at home</sub></td>
  </tr>
</table>

## Versions

| | **v1.0 · the original** | **v2 · on steroids** |
|---|---|---|
| **Status** | ✅ Works. It's the one we presented in 2023, the one in the photos and the GIF | 🧪 Beta. It builds and passes its tests on a PC, but **it hasn't run on a real remote yet** |
| **Signals** | its own `.db` files | Flipper Zero `.ir` files: the thousands of remotes in [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) work as they are |
| **Extras** | — | universal off, folders, fast lists, a script that fills the card, and fixes for v1.0's known issues |
| **Board** | [rev A](hardware/pcb), etched at home | [rev B](hardware/pcb-rev-b), ready to order. Rev A has the same pins |
| **Get it** | [v1.0.0](https://github.com/G4BY0/ir-databank/releases/tag/v1.0.0) · branch [`main`](https://github.com/G4BY0/ir-databank/tree/main) | [v2.0.0-beta.1](https://github.com/G4BY0/ir-databank/releases/tag/v2.0.0-beta.1) · branch [`v2`](https://github.com/G4BY0/ir-databank/tree/v2) |

## Features

| | |
|---|---|
| 📥 **Learns any IR remote** | 38 kHz receiver + [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266), which decodes more than 100 protocols, air conditioners included |
| 🗂️ **Profiles & sub-profiles** | device → buttons, one file per device on the microSD |
| ⌨️ **On-screen keyboard** | name everything with the D-pad: letters, numbers, symbols and caps |
| 📤 **Send** | pick a profile, pick a button, fire. The list stays open for repeated presses |
| 🔋 **Rechargeable** | 1S LiPo with a USB-C charger and a battery indicator |
| 💤 **Shutdown & reset** | SHUTDOWN from the menu, hold BACK 5 s to restart |
| ❓ **Built-in help** | HELP shows a QR code that opens the [user guide](docs/user-guide.md) on your phone |
| 🩺 **Diagnostics** | services, free storage and CPU speed |

## How it works

```mermaid
flowchart LR
    REMOTE([📺 original remote]) -- IR 38 kHz --> RX[VS1838B<br/>receiver]
    RX --> ESP
    subgraph ESP [ESP32]
        IR[Infrared<br/>IRremoteESP8266]
        UI[menus · cursor<br/>on-screen keyboard]
        BANK[Profiles<br/>SD storage]
    end
    IR --> TX[IR LED<br/>+ 2N3904] -- IR --> DEVICE([❄️ device])
    BTN[[6 buttons]] --> UI
    UI --> OLED[[128×64 OLED]]
    BANK <--> SD[(microSD)]
```

**Learn:** `EDIT → ADD SUBPROFILE` → choose the profile → point the original remote at the receiver and press the button → type a name → it's saved to the card.

**Send:** `PROFILES` → choose the profile → choose the button → the IR LED fires it.

## Hardware

> [!NOTE]
> **There are two board revisions.** The photos and the GIF show **rev A**: the board we designed and etched by hand in 2023, with the IR receiver moved to GPIO 15 with a jumper wire. **Rev B** is the same board with the fixes it needed, ready to order from a PCB fab. If you build one, use rev B. Rev A stays in the repo exactly as it was.

### Rev A vs rev B

| | Rev A · 2023, the one in the photos | Rev B · recommended |
|---|---|---|
| IR receiver | routed to GPIO 13, moved to 15 with a jumper | routed to GPIO 15 |
| IR LED | no resistors | 22 Ω in series with the LED (R4), 1 kΩ on the transistor base (R5) |
| Battery sense | divider on the supply input (reads the 5 V boost if it's fed from it), switched by a BC546 | 100 kΩ + 100 kΩ divider straight from the battery (J4), always on, 100 nF filter |
| RIGHT button | its track touches the switch leg tied to the other side | rerouted |
| Charger status wires | wire pads to GPIO 34 and 15 | removed (the firmware never read them) |
| KiCad check | 115 DRC violations, 12 of them errors | DRC: 0 errors, 0 unconnected, matches the schematic · ERC: 0 errors |
| Made for | etching at home | a PCB fab (or etching at home) |

Same outline, holes and OLED/button/LED/receiver positions: the same case and keycaps fit both.

### Bill of materials (rev B)

| Qty | Part | Notes |
|:---:|---|---|
| 1 | **NodeMCU-32S** (ESP32-WROOM-32, 30 pins) | any 30-pin ESP32 DevKit V1 fits the footprint |
| 1 | **128×64 I²C OLED**, SH1106 driver | 4-pin header: GND, VCC, SCL, SDA |
| 1 | **microSD module** (SPI) | powered from 3.3 V, see the [build guide](docs/build-guide.md#microsd-module) |
| 1 | **VS1838B** IR receiver | 38 kHz |
| 1 | **IR LED**, 940 nm, 5 mm | mounted lying down, pointing out of the end |
| 1 | 2N3904 | IR LED driver |
| 1 | 22 Ω resistor, 0805 (R4) | in series with the IR LED (~80 mA pulses) |
| 1 | 1 kΩ resistor, 1206 (R5) | base of the 2N3904 |
| 2 | 100 kΩ resistor (R1, R2) | battery divider |
| 1 | 100 nF capacitor (C1) | filter on the battery reading |
| 1 | 2-pin header (J4) | sense wire to the battery + (before the boost) |
| 6 | 6×6 mm tactile switch, 4.3 mm | UP, DOWN, LEFT, RIGHT, ENTER, BACK |
| 1 | **1S LiPo** battery (3.7 V) | |
| 1 | **USB-C LiPo charger** (TP4056) | |
| 1 | **5 V boost converter** | LiPo → 5 V for the DevKit's `VIN` |
| — | 2.54 mm screw terminals or pin headers, wire | J1 (SD), J2 (OLED), J3 (power) |
| 1 | 3D-printed case + 6 keycaps | [`hardware/enclosure`](hardware/enclosure) |

R4 and R5 are surface-mount (0805 and 1206) because they sit right next to the LED and under the edge of the DevKit; both are easy to solder by hand. Rev A has a BC546, a 630 kΩ and two 10 kΩ instead, and no R4, R5, C1 or J4. Exact lists exported from the schematics: [rev B](hardware/pcb-rev-b/bom.csv) · [rev A](hardware/bom.csv).

### Pinout

| Function | GPIO | Notes |
|---|:---:|---|
| OLED SDA / SCL | 21 / 22 | I²C, address `0x3C` |
| microSD CS · SCK · MISO · MOSI | 5 · 18 · 19 · 23 | VSPI |
| IR receiver | 15 | rev A routes it to 13 (ours got damaged and we added a jumper to 15) |
| IR LED (2N3904 base) | 4 | |
| UP · DOWN · LEFT · RIGHT | 26 · 14 · 32 · 27 | to GND, internal pull-ups |
| ENTER · BACK | 25 · 33 | to GND, internal pull-ups |
| Battery sense (ADC) | 35 | divider ÷2 |
| Battery-sense enable | 2 | rev A only (drives the BC546); unused in rev B |
| Charger status | 34 | rev A only |

### PCB

<div align="center">
<img src="docs/img/pcb-rev-b-top.png" alt="Rev B PCB, top side render" width="49%">
<img src="docs/img/pcb-rev-b-bottom.png" alt="Rev B PCB, bottom side render" width="49%">
</div>

Two-layer board, **125.2 × 41.2 mm**. The OLED and the buttons go on the front; the ESP32 DevKit, the microSD module, the receiver and the IR LED go on the back.

| File | What it is |
|---|---|
| [`hardware/pcb-rev-b/`](hardware/pcb-rev-b) | **rev B** KiCad project (KiCad 10) |
| `…/schematic.pdf` | the schematic, ready to read |
| `…/fabrication/ir-databank-rev-b-gerbers.zip` | gerbers + drill file, ready for JLCPCB, PCBWay & co. |
| `…/toner-transfer/*.pdf` | copper layers 1:1, normal and mirrored, for etching at home |
| [`hardware/pcb/`](hardware/pcb) | **rev A**, as we built it (KiCad 7, opens in 8 to 10), with the same set of files |
| `hardware/pcb/modelos/` | custom footprints, ESP32 symbol and STEP models for the 3D view (used by both) |

> [!NOTE]
> Rev B passes KiCad's checks with 0 errors. What's left are warnings: silkscreen lines over pads (the gerbers are exported with the silkscreen clipped by the solder mask, as fabs do anyway) and footprints that differ from the copies in KiCad 10's library. **Rev B hasn't been fabricated yet.**

### Case

[`hardware/enclosure/case.stl`](hardware/enclosure/case.stl) (both halves on one plate, 128 × 130 × 14 mm) and [`keycaps.stl`](hardware/enclosure/keycaps.stl) (the 6 caps). GitHub shows both in 3D if you click them. Step-by-step assembly in the **[build guide](docs/build-guide.md)**.

## Firmware

PlatformIO + Arduino on the ESP32, with FreeRTOS tasks for the user interface, the battery indicator, the emergency restart and the watchdog.

| Module | Job |
|---|---|
| `Interface` | menus and every flow (learn, send, add, delete) |
| `Tools/Cursor` | scrolling lists with pages |
| `Tools/Writter` | the on-screen keyboard |
| `Tools/UserInterface` | status bar (battery) |
| `Storage/Profiles` | profiles and sub-profiles on the microSD |
| `Infrared` | capture and replay with IRremoteESP8266 |
| `Modes/*` | HELP (QR), DIAGNOSTICS, shutdown |

Resource usage on a NodeMCU-32S: **RAM 8.5 %** · **Flash 45 %**.

## Flashing

**Option A: prebuilt binary.** Download `ir-databank-<version>-nodemcu-32s.bin` from the [latest release](https://github.com/G4BY0/ir-databank/releases/latest). It already includes the bootloader and the partition table, so it goes at address `0x0`:

```bash
esptool.py --chip esp32 --port COM3 write_flash 0x0 ir-databank-v1.0.0-nodemcu-32s.bin
```

No Python? Use [ESP Tool](https://espressif.github.io/esptool-js/) in Chrome or Edge: connect, add the file at `0x0`, *Program*.

**Option B: build from source** with [PlatformIO](https://platformio.org/) (VS Code extension or CLI):

```bash
git clone https://github.com/G4BY0/ir-databank.git
cd ir-databank/firmware

pio run -t upload      # build and flash
pio device monitor     # (optional) serial log at 115200
```

Every push builds the firmware on GitHub Actions. Pushing a `v*` tag attaches the binaries to a release.

## Usage

| Button | In lists | In the keyboard |
|---|---|---|
| ▲ ▼ | move | move |
| ◀ ▶ | back / select | move |
| ENTER (center) | select | press the highlighted key (`snd` saves, `del` erases) |
| BACK | back | cancel |

Main menu: **PROFILES** (send) · **EDIT** (add / delete) · **HELP** · **SHUTDOWN** · **DIAGNOSTICS**

<div align="center">
<img src="docs/img/screens.jpg" alt="Real screens: main menu, profile list, waiting for a signal and the on-screen keyboard" width="80%">
</div>

The whole walkthrough, with tips for capturing tricky remotes, is in the **[user guide](docs/user-guide.md)** (the HELP QR opens it).

## microSD card

Format the card as **FAT32**. The remote creates what it needs:

```
/
├── LG TV.db           ← one file per profile, holds its sub-profiles
├── Air conditioner.db
└── RESERVED.db        ← scratch file used when deleting
```

The `.db` files are binary. Details and limitations in [docs/sd-card.md](docs/sd-card.md).

## Known issues

v1.0 is the version we presented in 2023, published unchanged except for the [cleanup](CHANGELOG.md). It works (that's the GIF at the top), but these are known:

- **Adding a sub-profile wipes the profile's other sub-profiles.** The file is opened with `FILE_WRITE`, which truncates on the ESP32, so each profile keeps only its last signal.
- **DELETE SUBPROFILE doesn't delete.** The remaining sub-profiles are copied to `RESERVED.db`, but that copy never replaces the original.
- **Signals IRremoteESP8266 can't decode (`UNKNOWN`) aren't really saved.** The record stores a pointer to the capture buffer instead of the timings, so they replay only until the next capture or reboot. Decoded protocols (NEC, Samsung, Sony, most ACs…) are saved fine.
- **The battery always reads 100 %.**
- Pressing UP on *ADD PROFILE* in the EDIT menu can crash the remote. Hold BACK 5 s to restart.
- Menu text can overlap while the cursor moves, and the page counter can show things like `2/1`.
- *Free storage* in DIAGNOSTICS shows the number of digits, not bytes.

The hardware issues of rev A are fixed in [rev B](#rev-a-vs-rev-b). The firmware ones are fixed in **v2**, which is in beta until it runs on a real remote: see [versions](#versions).

## Repository layout

```
ir-databank/
├── firmware/                 PlatformIO project
│   ├── platformio.ini
│   ├── include/  src/        firmware sources
│   └── lib/QRCode            QR generator (renamed copy, avoids a clash with ESP-IDF)
├── hardware/
│   ├── pcb-rev-b/            rev B: KiCad project, schematic PDF, gerbers, toner-transfer PDFs, BOM
│   ├── pcb/                  rev A (2023, as built): the same set of files
│   ├── enclosure/            case.stl, keycaps.stl
│   └── bom.csv               rev A bill of materials
└── docs/
    ├── build-guide.md        building the hardware
    ├── user-guide.md         using the remote
    ├── sd-card.md            what's on the microSD
    └── img/                  photos, renders and the demo GIF
```

## Roadmap

- [ ] **v2 firmware**, [in beta](#versions) until it's tested on the remote: signals stored in the Flipper Zero `.ir` text format, so raw signals survive, files are readable on a PC, and the thousands of remotes in [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) (public domain) work out of the box. Fixes the storage bugs and the battery reading.
- [ ] Use [oled-virtual-keyboard](https://github.com/G4BY0/oled-virtual-keyboard), the library that grew out of this project's keyboard.
- [x] **PCB rev B:** fab-ready, receiver on GPIO 15, resistors for the IR LED, battery sensed from the battery itself
- [ ] Order rev B from a fab and build one
- [ ] microSD socket on the board instead of the module
- [ ] More range: 2–3 IR LEDs driven by a MOSFET.

## Contributing

Bugs, ideas, remotes that don't work, improvements to the board or the case: all welcome. [Open an issue](https://github.com/G4BY0/ir-databank/issues/new/choose) (there are forms for bugs, feature ideas and remotes) or send a pull request. How to build, test and propose changes is in [CONTRIBUTING.md](CONTRIBUTING.md). English or Spanish, whichever you prefer.

## Authors and credits

We designed and built it together in 2023, in our last year of high school:

- **Gabriel Guereta Tadei** · [@G4BY0](https://github.com/G4BY0)
- **Melvin Schwartzbart** · [@melvinsch](https://github.com/melvinsch)
- **Joaquín Torres** · [@joaquintorress](https://github.com/joaquintorress)

Built on [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266), [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) and [SH110X](https://github.com/adafruit/Adafruit_SH110x), [QRCode](https://github.com/ricmoo/QRCode) by Richard Moore, [IniFile](https://github.com/stevemarple/IniFile), [NTPClient](https://github.com/arduino-libraries/NTPClient) and [ESP32Time](https://github.com/fbiego/ESP32Time). The on-screen keyboard started from [Mebowfen's](https://github.com/mebowfen/mebowfen_arduino_creations) OLED keyboard. Each library keeps its own license.

In the KiCad projects, the ESP32 DevKit symbol and footprint and the ESP32 and OLED 3D models come from [SnapEDA](https://www.snapeda.com), under [CC BY-SA 4.0 with its Design Exception](https://support.snapmagic.com/en/articles/2957814-what-is-the-license-for-symbols-and-footprints). The OLED footprint and the microSD module's 3D model were also made by other people. Our MIT license doesn't cover those files.

---

<div align="center">

Made in Argentina by Gabriel, Melvin and Joaquín · [MIT](LICENSE) license

</div>
