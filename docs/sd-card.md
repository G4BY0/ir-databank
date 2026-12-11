# microSD card

What IR Databank keeps on the card, and how.

## Preparing the card

Any microSD card formatted as **FAT32** works. On boot the remote creates the `/infrared` folder. Make a backup before trying new firmware.

## Layout

```
/infrared/
├── LG TV.ir                 a profile (device): one .ir file
├── Air conditioner.ir
└── TVs/                     folders, as deep as you want
    └── Samsung/
        └── Samsung_TV.ir
```

- `ADD PROFILE` creates `/infrared/<name>.ir` with just the header. It refuses names that already exist.
- `ADD SUBPROFILE` appends a signal at the end of the file.
- `DELETE SUBPROFILE` rewrites the file without that signal (through `/infrared/.tmp.ir`).
- Files and folders starting with `.`, and files that don't end in `.ir`, are hidden from the list.

## The `.ir` format

It's the text format of the Flipper Zero: one file per profile, one named block per sub-profile, `#` lines are comments.

```
Filetype: IR signals file
Version: 1
# 
name: Power
type: parsed
protocol: NEC
address: 04 00 00 00
command: 08 00 00 00
# 
# learned: UNKNOWN
name: Cool_24
type: raw
frequency: 38000
duty_cycle: 0.330000
data: 3400 1700 450 1300 450 450 450 1300 …
```

| Field | Meaning |
|---|---|
| `type: parsed` | the signal is described by `protocol`, `address` and `command` (bytes in little-endian order) |
| `type: raw` | the signal is a list of `data` timings in microseconds: mark, space, mark… sent at `frequency` Hz |

Names can repeat inside a file: the Flipper's universal remotes have one `Power` per brand. IR Databank tells them apart by their position.

**What IR Databank writes.** Everything it learns is saved as `raw`, with a comment saying what IRremoteESP8266 recognized (`# learned: NEC 0x20DF10EF, 32 bits`). Raw works for every remote, even the ones no library knows, and it survives reboots.

**What it can send.** `raw`, and `parsed` signals with these protocols, rebuilt with the same bit layouts and timings the Flipper uses:

| Protocol | Typical brands | Carrier |
|---|---|:---:|
| `NEC`, `NECext`, `NEC42`, `NEC42ext` | LG and a great many others | 38 kHz |
| `Samsung32` | Samsung | 38 kHz |
| `SIRC`, `SIRC15`, `SIRC20` | Sony | 40 kHz |
| `Kaseikyo` | Panasonic | 38 kHz |
| `RC5`, `RC5X`, `RC6` | Philips | 36 kHz |
| `RCA` | RCA | 38 kHz |
| `Pioneer` | Pioneer | 40 kHz |

## Flipper-IRDB

[Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) (CC0, public domain) is a community collection of thousands of `.ir` files. [`tools/load-irdb.ps1`](../tools/load-irdb.ps1) copies the categories you pick into `/infrared` ([how to use it](user-guide.md#load-remotes-from-flipper-irdb)), or you can copy its folders by hand. They show up in PROFILES. Files are read line by line, so even the biggest raw files fit.

## Files from v1.0

v1.0 stored each profile as `/<name>.db`: a binary copy of IRremoteESP8266's `decode_results` structure for each sub-profile, plus `RESERVED.db`. Those files can't be converted reliably (for unknown protocols they only held a pointer to RAM), so v2 ignores them: learn those buttons again or find the remote in Flipper-IRDB.
