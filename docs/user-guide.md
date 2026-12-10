# User guide

How to use IR Databank, from the first boot to your first saved remote. This is the page the **HELP** QR code opens.

- [Before you start](#before-you-start)
- [Buttons](#buttons)
- [Main menu](#main-menu)
- [Save a button from a remote](#save-a-button-from-a-remote)
- [Send a saved button](#send-a-saved-button)
- [Delete](#delete)
- [The on-screen keyboard](#the-on-screen-keyboard)
- [HELP, SHUTDOWN and DIAGNOSTICS](#help-shutdown-and-diagnostics)
- [Tips for capturing signals](#tips-for-capturing-signals)
- [Troubleshooting](#troubleshooting)

<p align="center"><img src="img/screens.jpg" alt="Main menu, profile list, waiting for a signal and the on-screen keyboard" width="90%"></p>

## Before you start

1. Format a microSD card as **FAT32** and put it in the remote.
2. Charge it over USB-C (it also works plugged in).
3. Turn it on: you land on the main menu. The number at the top left is the battery.

A **profile** is a device (`TV`, `Air`, `Projector`) and a **sub-profile** is one of its buttons (`Power`, `Vol+`, `Cool 24`). First you create the profile, then you add its buttons.

## Buttons

```
        ▲
    ◀  ENTER  ▶          BACK: the lone button below the D-pad
        ▼
```

| Button | In menus and lists | In the keyboard |
|---|---|---|
| ▲ ▼ | move the cursor | move |
| ▶ or ENTER | select | ▶ moves · ENTER presses the key |
| ◀ or BACK | go back | ◀ moves · BACK cancels |

Long lists are split into pages; the counter at the bottom right shows the page.

**Hold BACK for 5 seconds** at any time to restart the remote.

## Main menu

| Option | What it does |
|---|---|
| **PROFILES** | browse what you saved and send it |
| **EDIT** | add or delete profiles and sub-profiles |
| **HELP** | QR code to this guide |
| **SHUTDOWN** | turns the screen and the card off; press any button to wake it up |
| **DIAGNOSTICS** | services, free storage and CPU speed |

## Save a button from a remote

1. **Create the device:** `EDIT → ADD PROFILE`, type its name (for example `TV`) and choose `snd`.
2. **Add the button:** `EDIT → ADD SUBPROFILE` and pick the profile.
3. The screen says *Prepared to Receive IR SIGNAL*. Point the original remote at the front of IR Databank, **5 to 10 cm away**, and press the button **once**, briefly.
4. Type the button's name (`Power`) and choose `snd`. You'll see *Storing…* and you're back in the menu.

To cancel while it's waiting for the signal, press any button on IR Databank.

> [!WARNING]
> **v1.0:** every profile keeps **only its last sub-profile**: adding a second one replaces the first. Until v2, create one profile per button you need (`TV Power`, `TV Vol+`…). See [known issues](../README.md#known-issues).

## Send a saved button

1. `PROFILES` and pick the device.
2. Pick the button and press **ENTER**: the IR LED fires it.
3. The list stays open, so you can press ENTER again (to turn the volume up several steps, for example). **BACK** to leave.

Aim the front of the remote at the device, as you would with the original.

## Delete

- `EDIT → DELETE PROFILE`: pick it and it's gone, with all its buttons.
- `EDIT → DELETE SUBPROFILE`: **doesn't work in v1.0** (known issue). Delete the profile and create it again.

## The on-screen keyboard

```
 aaa123_                ← what you typed
 ──────────────────┬─────
                   │ snd   save the name
  three rows of    │ ext   letters ⇄ numbers and symbols
  letters (or      │ cap   UPPER / lower case
  numbers/symbols) │ del   erase the last character
```

Move with the arrows and press ENTER on each key. `snd` finishes, BACK cancels. Names can be up to 29 characters, but the screen shows about 20 per line.

## HELP, SHUTDOWN and DIAGNOSTICS

- **HELP** shows a QR code. Scan it with your phone to open this guide. Any button closes it.
- **SHUTDOWN** turns off the screen and the microSD card. Any button turns it back on.
- **DIAGNOSTICS** lists the services (clock, Wi-Fi, Bluetooth), free storage and CPU speed. Any button closes it.

## Tips for capturing signals

- **Air conditioners send the whole state in each press** (mode, temperature, fan). Set the original remote to what you want (`Cool 24 °C`, `Off`…) and capture *that* press. One sub-profile per state you use.
- **Too far or too close** both fail: 5 to 10 cm, straight at the receiver.
- **Fluorescent lights and direct sun** add noise. If the capture fails, try somewhere else.
- **Press briefly.** Holding the button makes many remotes send repeat codes instead of the command.
- Name things so you know them on a 21-character line: `AC Cool24`, `TV Power`.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| *No profiles stored* | the card is empty, or not detected: check it's FAT32 and fully inserted |
| It never leaves *Waiting For Response* | the remote is too far or not 38 kHz (a few brands use 36 or 56 kHz), or its batteries are flat. Check the original with a phone camera: you should see the LED blink |
| It sends but the device ignores it | aim better and get closer. A signal the library couldn't decode only replays until the next capture or reboot in v1.0: capture it again |
| A profile has only the last button | v1.0 known issue: one profile per button until v2 |
| Battery always says 100 % | v1.0 known issue |
| It froze | hold BACK 5 s |
