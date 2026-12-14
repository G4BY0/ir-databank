# Contributing

Thanks for wanting to help! IR Databank started as our school project and it's open to anyone who wants to make it better: firmware, board, case, docs, or just telling us what doesn't work. English or Spanish, whichever you prefer.

## Report a bug, or a remote that doesn't work

[Open an issue](https://github.com/G4BY0/ir-databank/issues/new/choose) and pick a form:

- **Bug report**: something in the remote doesn't behave as it should.
- **Remote that doesn't work**: a device it can't learn or control, or a Flipper-IRDB file that fails.
- **Feature idea**: something you'd like it to do.

What helps the most: the firmware version (DIAGNOSTICS shows it), the board revision (rev A or rev B), the serial log at 115200 baud, and for remotes, the block of the `.ir` file.

## Suggest an idea

Use the **Feature idea** form. For big changes (a new mode, a board revision, a new file format), open an issue first so we can talk it over before you put in the work.

## Send a pull request

1. Fork the repo and create a branch from `main`.
2. Keep each pull request about one thing.
3. Fill in the template: what changes, why, and how you checked it.

### Firmware

- Build: `cd firmware && pio run` ([PlatformIO](https://platformio.org/)).
- Host tests for the `.ir` storage and the IR encoders: `bash firmware/test/host/run.sh` (needs `g++`: Linux, macOS or WSL on Windows; CI runs them on every pull request).
- New code and comments in English, in the style of the file you're touching.
- If you change what goes on the microSD card, update [docs/sd-card.md](docs/sd-card.md).

### SD loader

- `tools/load-irdb.ps1` has to work in Windows PowerShell 5.1 (the one that comes with Windows) and in PowerShell 7. Its tests need no network and no card: `powershell -ExecutionPolicy Bypass -File tools\test\load-irdb.test.ps1`, or `pwsh tools/test/load-irdb.test.ps1`. CI runs both.

### Hardware

- KiCad 10. Work on [`hardware/pcb-rev-b`](hardware/pcb-rev-b), or in a new folder for a new revision. [`hardware/pcb`](hardware/pcb) is rev A as we built it, and it stays that way.
- Before the pull request: ERC and DRC with 0 errors (`kicad-cli sch erc`, `kicad-cli pcb drc --schematic-parity`), then export the gerbers, the schematic PDF and the BOM again.
- The ESP32 DevKit and the microSD module sit over the back of the board on headers, and the IR LED lies down at the end: keep tall parts out from under them (KiCad's DRC doesn't see this, check the 3D view).

### Releases

Bump `FW_VERSION` in [`firmware/platformio.ini`](firmware/platformio.ini), add the changes to [CHANGELOG.md](CHANGELOG.md) and push a `vX.Y.Z` tag: a tag with a suffix, like `v2.0.0-beta.1`, comes out as a pre-release. The HELP QR opens the guide at that tag, so it has to match `FW_VERSION`. CI builds the firmware and publishes the release with the binaries, the SD loader, gerbers, schematic and STL files.

## License

By contributing, you agree that your work is released under the project's [MIT license](LICENSE).
