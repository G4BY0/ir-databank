# User guide

How to use IR Databank, from the first boot to your first saved remote. This is the page the **HELP** QR code opens.

> This guide is for firmware **v2**. For v1.0 (the 2023 version), see the [v1.0.0 guide](https://github.com/G4BY0/ir-databank/blob/v1.0.0/docs/user-guide.md).

- [Before you start](#before-you-start)
- [Buttons](#buttons)
- [Main menu](#main-menu)
- [Save a button from a remote](#save-a-button-from-a-remote)
- [Send a saved button](#send-a-saved-button)
- [Universal off](#universal-off)
- [Load remotes from Flipper-IRDB](#load-remotes-from-flipper-irdb)
- [Delete](#delete)
- [The on-screen keyboard](#the-on-screen-keyboard)
- [HELP, SHUTDOWN and DIAGNOSTICS](#help-shutdown-and-diagnostics)
- [Tips for capturing signals](#tips-for-capturing-signals)
- [Troubleshooting](#troubleshooting)

<p align="center"><img src="img/screens.jpg" alt="Main menu, profile list, waiting for a signal and the on-screen keyboard" width="90%"></p>

## Before you start

1. Format a microSD card as **FAT32** and put it in the remote.
2. Charge it over USB-C (it also works plugged in).
3. Turn it on: you land on the main menu, and the card gets an `infrared` folder. The number at the top left is the battery.

A **profile** is a device (`TV`, `Air`, `Projector`) and a **sub-profile** is one of its buttons (`Power`, `Vol+`, `Cool 24`). First you create the profile, then you add its buttons. On the card, each profile is a `.ir` file inside `infrared`.

## Buttons

```
        ▲
    ◀  ENTER  ▶          BACK: the lone button below the D-pad
        ▼
```

| Button | In menus and lists | In the keyboard |
|---|---|---|
| ▲ ▼ | move the cursor · **hold to jump a page at a time** | move |
| ▶ or ENTER | select | ▶ moves · ENTER presses the key |
| ◀ or BACK | go back (one folder up in the profile list) | ◀ moves · BACK cancels |

Long lists are split into pages; the counter at the bottom right shows the page. In the profile list, folders end in `/`.

**Hold BACK for 5 seconds** at any time to restart the remote.

## Main menu

| Option | What it does |
|---|---|
| **PROFILES** | browse what you saved and send it |
| **EDIT** | add or delete profiles and sub-profiles |
| **UNIVERSAL OFF** | turns off any device: sends every power-off code in a folder, one after another |
| **HELP** | QR code to this guide |
| **SHUTDOWN** | turns the screen and the card off; press any button to wake it up |
| **DIAGNOSTICS** | services, free storage, CPU speed and firmware version |

## Save a button from a remote

1. **Create the device:** `EDIT → ADD PROFILE`, type its name (for example `TV`) and choose `snd`.
2. **Add the button:** `EDIT → ADD SUBPROFILE` and pick the profile.
3. The screen says *Prepared to Receive IR SIGNAL*. Point the original remote at the front of IR Databank, **5 to 10 cm away**, and press the button **once**, briefly.
4. Type the button's name (`Power`) and choose `snd`. You'll see *Storing…* and you're back in the menu.

Repeat step 2 to 4 for every button you want. To cancel while it's waiting for the signal, press any button on IR Databank.

## Send a saved button

1. `PROFILES`, open folders if you have them, and pick the device.
2. Pick the button and press **ENTER**: the IR LED fires it.
3. The list stays open, so you can press ENTER again (to turn the volume up several steps, for example). **BACK** returns to the folder you were in.

Aim the front of the remote at the device, as you would with the original.

## Universal off

For when you don't know which remote a TV uses, or just want to turn it off. With [Flipper-IRDB](#load-remotes-from-flipper-irdb) on the card:

1. `UNIVERSAL OFF`, open folders until you reach the one you want (for example `TVs/`) and choose **[ALL HERE]**. It includes every sub-folder.
2. Aim at the device and press **ENTER**.
3. It sends the power-off code of each remote, one after another, and shows how many it sent. **Press any button as soon as the device turns off.**

Good to know:

- If a remote has a code that only turns off (`Power_off`, `Off`), it uses that one. If it only has a power toggle, it sends the toggle, and a device that was already off could turn on.
- Codes that are the same are sent only once, so it goes faster than it looks: the 406 remotes in Flipper-IRDB's `TVs` folder come down to about 100 codes.
- Doesn't react? Its code may not be in that folder, or it uses a protocol IR Databank can't send yet.

## Load remotes from Flipper-IRDB

[Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) has thousands of remotes for TVs, air conditioners, projectors, audio and more, in the format IR Databank uses. They're public domain.

### With the script

1. Download this repository (*Code → Download ZIP*) and unzip it.
2. Put the card in your PC, open PowerShell in that folder and run:

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools\load-irdb.ps1
   ```

3. It finds the card, downloads Flipper-IRDB and asks which categories you want. **Enter** takes all of them, about 2,000 remotes, except `_Converted_`: another 7,000 that come from other databases, many with codes instead of button names.
4. Eject the card and put it back in the remote: `PROFILES → TVs/ → Samsung/ →` the model → the button.

It only adds files: the ones already on your card stay as they are. Run it again to add categories, or to finish a copy that was cut short. To skip the questions, add `-Card E: -Categories TVs,ACs`.

On **macOS and Linux** it runs with [PowerShell 7](https://learn.microsoft.com/powershell/scripting/install/installing-powershell), giving it the card's path: `pwsh tools/load-irdb.ps1 -Card /Volumes/IRBANK`.

### By hand

Download [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) from GitHub (*Code → Download ZIP*), unzip it and copy the folders you want (`TVs`, `ACs`, `Projectors`…) into the card's `infrared` folder.

### Find your model

Not sure which model you have? Try the files in the brand's folder one by one until the device responds. A screen saying *Not supported:* and a protocol name means that file uses one IR Databank can't send yet.

## Delete

- `EDIT → DELETE PROFILE`: pick it, then **Delete** (the cursor starts on *Cancel*). Its buttons go with it.
- `EDIT → DELETE SUBPROFILE`: pick the profile, then the button, then **Delete**.

## The on-screen keyboard

```
 aaa123_                ← what you typed
 ──────────────────┬─────
                   │ snd   save the name
  three rows of    │ ext   letters ⇄ numbers and symbols
  letters (or      │ cap   UPPER / lower case
  numbers/symbols) │ del   erase the last character
```

Move with the arrows and press ENTER on each key. `snd` finishes, BACK cancels. Names can be up to 29 characters, but the screen shows about 20 per line. Characters a file name can't have (`/ \ : * ? " < > |`) become `_` in profile names.

## HELP, SHUTDOWN and DIAGNOSTICS

- **HELP** shows a QR code. Scan it with your phone to open this guide. Any button closes it.
- **SHUTDOWN** turns off the screen and the microSD card. Any button turns it back on.
- **DIAGNOSTICS** lists the services (clock, Wi-Fi, Bluetooth), the free space on the card, the CPU speed and the firmware version. Any button closes it.

## Tips for capturing signals

- **Air conditioners send the whole state in each press** (mode, temperature, fan). Set the original remote to what you want (`Cool 24 °C`, `Off`…) and capture *that* press. One sub-profile per state you use.
- **Too far or too close** both fail: 5 to 10 cm, straight at the receiver.
- **Fluorescent lights and direct sun** add noise. If the capture fails, try somewhere else.
- **Press briefly.** Holding the button makes many remotes send repeat codes instead of the command.
- Name things so you know them on a 21-character line: `AC Cool24`, `TV Power`.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| *No profiles stored* | the `infrared` folder is empty, or the card isn't detected: check it's FAT32 and fully inserted |
| *Couldn't Succeded Creating The Profile* | there's already a profile with that name |
| *Empty folder* | that folder has no `.ir` files or sub-folders |
| *Not supported:* + a protocol | the file uses a protocol IR Databank can't send yet |
| It never leaves *Waiting For Response* | the remote is too far or not 38 kHz (a few brands use 36 or 56 kHz), or its batteries are flat. Check the original with a phone camera: you should see the LED blink |
| It sends but the device ignores it | aim better and get closer, or capture it again more briefly |
| My v1.0 profiles are gone | v2 reads `.ir` files only: the old `.db` files are still on the card, but they need to be learned again |
| It froze | hold BACK 5 s |
