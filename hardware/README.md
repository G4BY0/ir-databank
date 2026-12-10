# Hardware

Two revisions of the same board: **rev B** is the one to build; **rev A** is the one we made in 2023 (the board in the photos), kept as it was. Same outline and part positions, so the same case fits both. What changed: [README → Rev A vs rev B](../README.md#rev-a-vs-rev-b).

| Path | What it is |
|---|---|
| [`pcb-rev-b/ir-databank-rev-b.kicad_pro`](pcb-rev-b/ir-databank-rev-b.kicad_pro) | **rev B** KiCad project (KiCad 10): schematic and board |
| [`pcb-rev-b/schematic.pdf`](pcb-rev-b/schematic.pdf) | rev B schematic as a PDF |
| [`pcb-rev-b/fabrication/ir-databank-rev-b-gerbers.zip`](pcb-rev-b/fabrication/ir-databank-rev-b-gerbers.zip) | rev B gerbers + Excellon drill file for a PCB fab |
| [`pcb-rev-b/toner-transfer/`](pcb-rev-b/toner-transfer) | rev B copper layers 1:1 (normal and mirrored) for etching at home |
| [`pcb-rev-b/bom.csv`](pcb-rev-b/bom.csv) | rev B bill of materials exported from the schematic |
| [`pcb-rev-b/lib/`](pcb-rev-b/lib) | ESP32 DevKit symbol for rev B (its 3V3 pin is a power output, so ERC is clean) |
| [`pcb/controlRemoto.kicad_pro`](pcb/controlRemoto.kicad_pro) | **rev A** KiCad project, as built (made in KiCad 7) |
| [`pcb/schematic.pdf`](pcb/schematic.pdf), [`pcb/fabrication/`](pcb/fabrication), [`pcb/toner-transfer/`](pcb/toner-transfer), [`bom.csv`](bom.csv) | the same set of files for rev A |
| [`pcb/modelos/`](pcb/modelos) | ESP32 DevKit symbol and footprint, OLED footprint, STEP models (ESP32, OLED, microSD), used by both |
| [`enclosure/case.stl`](enclosure/case.stl) | the case, both halves |
| [`enclosure/keycaps.stl`](enclosure/keycaps.stl) | the 6 keycaps |

**Checks on rev B** (KiCad 10, `kicad-cli`): ERC 0 errors · DRC 0 errors, 0 unconnected items, 0 schematic parity issues. The remaining warnings are silkscreen over pads (clipped in the gerbers) and footprints that differ from KiCad 10's library copies. Rev B hasn't been fabricated yet.

How to build it: [docs/build-guide.md](../docs/build-guide.md).

<p align="center"><img src="../docs/img/pcb-rev-b-3d.png" alt="3D render of the rev B board" width="80%"></p>
