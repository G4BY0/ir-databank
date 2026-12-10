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
- [Known hardware issues](#known-hardware-issues)

## Tools

Soldering iron, flux, multimeter, a USB cable for the ESP32 and a 3D printer (or a printing service). To make the board at home you also need a laser printer, glossy paper, an iron, ferric chloride and a 0.8–1 mm drill; or you can order it from a PCB fab.

## Parts

The full list is in the [README](../README.md#bill-of-materials), and the list exported from the schematic is in [`hardware/bom.csv`](../hardware/bom.csv). Schematic: [`hardware/pcb/schematic.pdf`](../hardware/pcb/schematic.pdf).

<p align="center"><img src="img/pcb-3d.png" alt="3D render of the PCB" width="70%"></p>

## PCB

Two layers, **125.2 × 41.2 mm**, 1.6 mm thick. The OLED and the six buttons go on the **front**; the ESP32 DevKit, the microSD module, the IR receiver and the IR LED go on the **back**.

<p align="center">
<img src="img/pcb-etched-front.jpg" alt="Front of the etched PCB" width="35%">
&nbsp;
<img src="img/pcb-etched-back.jpg" alt="Back of the etched PCB" width="35%">
</p>

### Option A: etch it at home (what we did)

1. Print the PDFs in [`hardware/pcb/toner-transfer`](../hardware/pcb/toner-transfer) on glossy paper with a **laser** printer, at **100 % scale** (turn off "fit to page"). Use the `-mirrored` files for toner transfer.
2. Iron each layer onto clean copper (front and back, aligned with the drill holes), peel the paper under water and touch up broken traces with a permanent marker.
3. Etch in ferric chloride, clean the toner off with acetone and drill.

### Option B: order it from a fab

Upload [`hardware/pcb/fabrication/ir-databank-gerbers.zip`](../hardware/pcb/fabrication/ir-databank-gerbers.zip) to JLCPCB, PCBWay or similar: 2 layers, 1.6 mm, any color. It's a small board, so it's one of the cheapest options.

> [!IMPORTANT]
> This is the board exactly as we built it, and KiCad's DRC has notes on it. Most are silkscreen over copper (the fab simply clips it), but check these two spots before ordering:
> - the **GPIO27** track touches an unused pad of **SW4** (RIGHT),
> - the **GND** pour on the front touches the unused pads of all six switches.
>
> On our home-made board it all worked, but move them in KiCad if you can. The KiCad project opens in KiCad 7 to 10; the 3D models of the ESP32, the OLED and the SD card are in `hardware/pcb/modelos`.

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

1. **Low parts first:** resistors (R1, R2 10 kΩ, R3 630 kΩ), transistors (Q1 2N3904, Q2 BC546/BC548) with their flat side as on the silkscreen.
2. **IR receiver and IR LED** at the end of the board (that end becomes the front of the remote). The LED's long leg (anode) goes to 3V3.
3. **The six buttons** on the front.
4. **Headers / terminal blocks** for the OLED (J2), the microSD module (J1) and power (J3).
5. **ESP32 DevKit** on female headers on the back, so you can take it out. Check the orientation against the silkscreen before soldering.

> [!NOTE]
> **IR receiver pin.** The PCB routes the receiver to **GPIO 13**. On our remote that pin got damaged, so we moved the receiver to **GPIO 15** with a wire, and the firmware uses 15. Building it new, you have two options: add the same wire (receiver OUT → GPIO 15), or leave the PCB as it is and change `InfraredReceiver::DATA` to `13U` in [`firmware/include/PIN.h`](../firmware/include/PIN.h).

## Power

```
LiPo 1S ── USB-C charger (TP4056) ── 5 V boost ── J3 (+ / GND) ── DevKit VIN
```

- The DevKit's regulator needs more than the 3.7 V a LiPo gives, which is why there's a boost converter to 5 V before `VIN`.
- The battery indicator reads `J3 +` through a ÷2 divider (R1, R2) on **GPIO 35**, switched on by Q2 from **GPIO 2**. See the issues below.
- The charger's status output goes to GPIO 34.

## Case

| File | What it is | Size |
|---|---|---|
| [`case.stl`](../hardware/enclosure/case.stl) | both halves of the case on one plate | 128 × 130 × 14 mm |
| [`keycaps.stl`](../hardware/enclosure/keycaps.stl) | the 6 keycaps | 103 × 7 × 6 mm |

We printed them in white PLA (0.2 mm layers) as they're laid out in the files. Put the keycaps on the switches, place the board in the bottom half and close the case with the screws at the corners.

## Firmware and first boot

Flash it as explained in the [README](../README.md#flashing). Open the serial monitor at **115200** baud: on boot it prints `Display Inicializado.`, `Botonera Inicializada.`, `Almacenamiento Inicializado.` and `Infrared Inicializado.`, and the main menu shows up on the screen. Then go to the [user guide](user-guide.md).

## Known hardware issues

Things we'd fix in a rev B of the board, and what to do about them if you build this one:

| Issue | What happens | What to do |
|---|---|---|
| IR receiver on GPIO 13 | our pin 13 got damaged | wire it to GPIO 15 (like ours) or change `PIN.h` |
| IR LED with no resistors | GPIO 4 drives Q1's base directly and the LED goes straight from 3V3 to Q1, so the current is only limited by the transistor | add ~1 kΩ in series with the base and ~10–22 Ω in series with the LED |
| Battery divider on `J3 +` | if J3 is fed from the boost, the divider measures the boost's 5 V and not the battery; with Q2 off, GPIO 35 sees that voltage through R1 | take R1 from the battery's + (before the boost) |
| Battery stuck at 100 % | known, also on the firmware side | fixed in v2 |
| microSD module made for 5 V | needs the regulator bypass above | use a 3.3 V module |
| Charger "standby" signal | GPIO 15 was taken by the receiver, so it isn't read anymore | — |
