# Build guide

Everything you need to build your own IR Databank: the board, the power, the case and the first boot.

- [Tools](#tools)
- [Parts](#parts)
- [PCB](#pcb)
- [microSD module](#microsd-module)
- [Soldering](#soldering)
- [Power](#power)
- [Case](#case)
- [Firmware and first boot](#firmware-and-first-boot)
- [Rev A issues, fixed in rev B](#rev-a-issues-fixed-in-rev-b)

## Tools

Soldering iron, flux, multimeter, a USB cable for the ESP32 and a 3D printer (or a printing service). To make the board at home you also need a laser printer, glossy paper, an iron, ferric chloride and a 0.8–1 mm drill; or you can order it from a PCB fab.

## Parts

The full list is in the [README](../README.md#bill-of-materials-rev-b), and the list exported from the schematic is in [`hardware/pcb-rev-b/bom.csv`](../hardware/pcb-rev-b/bom.csv). Schematic: [`hardware/pcb-rev-b/schematic.pdf`](../hardware/pcb-rev-b/schematic.pdf).

<p align="center"><img src="img/pcb-3d.png" alt="3D render of the PCB" width="70%"></p>

## PCB

Two layers, **125.2 × 41.2 mm**, 1.6 mm thick. The OLED and the six buttons go on the **front**; the ESP32 DevKit, the microSD module, the IR receiver and the IR LED go on the **back**.

**Build rev B** ([`hardware/pcb-rev-b`](../hardware/pcb-rev-b)). It's rev A with the fixes listed at the [end of this guide](#rev-a-issues-fixed-in-rev-b), and it passes KiCad's checks with 0 errors. Rev A ([`hardware/pcb`](../hardware/pcb)) is the board in the photos, kept as we built it.

<p align="center">
<img src="img/pcb-rev-b-3d.png" alt="3D render of the rev B board" width="60%">
</p>

### Option A: order it from a fab

Upload [`hardware/pcb-rev-b/fabrication/ir-databank-rev-b-gerbers.zip`](../hardware/pcb-rev-b/fabrication/ir-databank-rev-b-gerbers.zip) to JLCPCB, PCBWay or similar: 2 layers, 1.6 mm, any color. It's a small board, so it's one of the cheapest options.

### Option B: etch it at home (what we did with rev A)

<p align="center">
<img src="img/pcb-etched-front.jpg" alt="Front of the etched rev A board" width="35%">
&nbsp;
<img src="img/pcb-etched-back.jpg" alt="Back of the etched rev A board" width="35%">
</p>

1. Print the PDFs in `toner-transfer` ([rev B](../hardware/pcb-rev-b/toner-transfer), [rev A](../hardware/pcb/toner-transfer)) on glossy paper with a **laser** printer, at **100 % scale** (turn off "fit to page"). Use the `-mirrored` files for toner transfer.
2. Iron each layer onto clean copper (front and back, aligned with the drill holes), peel the paper under water and touch up broken traces with a permanent marker.
3. Etch in ferric chloride, clean the toner off with acetone and drill.

## microSD module

The usual blue microSD modules are made for 5 V: they carry a 3.3 V regulator and a level shifter. On this board the module is powered from **3.3 V**, which is too low for the regulator, so we modified ours to take 3.3 V directly: bypass the regulator by bridging its input and output pins (check with a multimeter that the card gets 3.3 V). A module made for 3.3 V works without changes.

| Module pin | Goes to |
|---|---|
| GND | GND |
| VCC | 3V3 |
| MISO | GPIO 19 |
| MOSI | GPIO 23 |
| SCK | GPIO 18 |
| CS | GPIO 5 |

## Soldering

For rev B:

1. **The two SMD resistors first**, on the back: **R4** (22 Ω, 0805) next to the IR LED and **R5** (1 kΩ, 1206) next to Q1. A drop of flux, tin one pad, slide the resistor in, then solder the other side.
2. **Low through-hole parts:** R1 and R2 (100 kΩ), C1 (100 nF), Q1 (2N3904) with its flat side as on the silkscreen.
3. **IR receiver and IR LED** at the end of the board (that end becomes the front of the remote). The LED lies down pointing out of the end; its long leg (anode) goes to the pad next to R4.
4. **The six buttons** on the front.
5. **Headers / terminal blocks** for the OLED (J2), the microSD module (J1), power (J3) and the battery sense wire (J4).
6. **ESP32 DevKit** on female headers on the back, so you can take it out. Check the orientation against the silkscreen before soldering.

> [!NOTE]
> **Rev A only.** Rev A has Q2 (BC546) and R3 (630 kΩ) on the battery divider, R1 and R2 are 10 kΩ, and it has no R4, R5, C1 or J4. It also routes the IR receiver to **GPIO 13**: on our remote that pin got damaged, so we moved the receiver to **GPIO 15** with a wire, and the firmware uses 15. Building a rev A new, add the same wire (receiver OUT → GPIO 15), or change `InfraredReceiver::DATA` to `13U` in [`firmware/include/PIN.h`](../firmware/include/PIN.h).

## Power

```
LiPo 1S ── USB-C charger (TP4056) ── 5 V boost ── J3 (+ / GND) ── DevKit VIN
```

- The DevKit's regulator needs more than the 3.7 V a LiPo gives, which is why there's a boost converter to 5 V before `VIN`.
- **Rev B:** run a wire from the **battery +** (before the boost) to **J4 pin 1**. The battery indicator reads it through a 100 kΩ + 100 kΩ divider (÷2) on **GPIO 35**; it draws about 20 µA.
- **Rev A:** the divider (10 kΩ + 10 kΩ, switched by Q2 from GPIO 2) hangs from `J3 +`, so if J3 is fed from the boost it measures 5 V instead of the battery. The charger's status output goes to GPIO 34.

## Case

| File | What it is | Size |
|---|---|---|
| [`case.stl`](../hardware/enclosure/case.stl) | both halves of the case on one plate | 128 × 130 × 14 mm |
| [`keycaps.stl`](../hardware/enclosure/keycaps.stl) | the 6 keycaps | 103 × 7 × 6 mm |

We printed them in white PLA (0.2 mm layers) as they're laid out in the files. Put the keycaps on the switches, place the board in the bottom half and close the case with the screws at the corners.

## Firmware and first boot

Flash it as explained in the [README](../README.md#flashing). Open the serial monitor at **115200** baud: on boot it prints `Display Inicializado.`, `Botonera Inicializada.`, `Almacenamiento Inicializado.` and `Infrared Inicializado.`, and the main menu shows up on the screen. Then go to the [user guide](user-guide.md).

## Rev A issues, fixed in rev B

What we found in rev A, and how rev B solves it. If you build a rev A, the last column is the workaround.

| Issue in rev A | What happens | Rev B | Workaround on rev A |
|---|---|---|---|
| IR receiver on GPIO 13 | our pin 13 got damaged | routed to GPIO 15 | wire it to GPIO 15, or change `PIN.h` |
| IR LED with no resistors | GPIO 4 drives Q1's base directly and the LED goes straight from 3V3 to Q1: the current is only limited by the transistor | 1 kΩ on the base (R5), 22 Ω in series with the LED (R4) | add them on wires |
| Battery divider on `J3 +` | if J3 is fed from the boost, the divider measures 5 V and not the battery; with Q2 off, GPIO 35 sees that voltage through R1 | divider taken from the battery itself through J4, always on, with a 100 nF filter | take R1 from the battery + |
| RIGHT button track | in the design, the GPIO 27 track touches the switch leg that's tied to the other side of the button | rerouted | check that SW4 doesn't read as pressed |
| GND pour on the switch legs | the front pour touches the unused legs of the six switches | the pour keeps its clearance | — |
| Charger status wires | wire pads for CHRG (GPIO 34) and STDBY (GPIO 15), and GPIO 15 ended up taken by the receiver | removed: the firmware never read them | — |
| Battery stuck at 100 % | also a firmware issue | fixed in firmware v2 | — |

Still worth knowing on both revisions: the usual microSD modules are made for 5 V and need the regulator bypass described in [microSD module](#microsd-module) (or use a 3.3 V module).
