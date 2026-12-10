# microSD card

What IR Databank keeps on the card, and how.

## Preparing the card

Any microSD card formatted as **FAT32** works. The remote creates its files on first use. Make a backup before trying new firmware.

## v1.0 format

```
/
├── <profile>.db     one per profile (device)
└── RESERVED.db      scratch file, used when deleting sub-profiles
```

- **A profile is a file.** `ADD PROFILE` creates `/<name>.db`, empty. `DELETE PROFILE` deletes it.
- **A sub-profile is a record inside that file:** a binary copy, straight from memory, of this structure:

  ```cpp
  struct storedIRDataStruct {
    decode_results results;          // IRremoteESP8266 2.8.6
    char nameSubProfile[30];         // the name typed on the keyboard
  };
  ```

  `decode_results` holds the detected protocol, the value or the state (for ACs), the number of bits and a **pointer** to the capture buffer.
- `RESERVED.db` and `config.ini` are hidden from the profile list.

### Limitations

Because each record is a raw memory copy:

- the files can't be read or edited on a PC, and they depend on the library version and the compiler that wrote them;
- for signals the library can't decode (`UNKNOWN`), the timings are **not** saved, only the pointer: they work until the next capture or reboot;
- each new sub-profile wipes the others, and deleting a sub-profile doesn't work (see [known issues](../README.md#known-issues)).

## v2: Flipper Zero `.ir` files

v2 stores everything in the text format the Flipper Zero uses: one `.ir` file per profile, one named signal per sub-profile.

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
name: Cool_24
type: raw
frequency: 38000
duty_cycle: 0.330000
data: 3400 1700 450 1300 450 450 450 1300 …
```

- `parsed` signals store the protocol, address and command; `raw` signals store the timings in microseconds (mark, space, mark…), so any remote works, even the ones no library knows.
- The files open in any text editor and can be shared with Flipper users.
- The [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB), thousands of remotes in the public domain (CC0), can be copied straight onto the card.
