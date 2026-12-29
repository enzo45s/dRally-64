# dRally-64

An unofficial Nintendo 64 port of **Death Rally** (Remedy / Apogee, 1996), built with
[libdragon](https://github.com/DragonMinded/libdragon) on top of
[dRally](https://github.com/urxp/dRally), urxp's open source reimplementation of the game engine.

N64 port by **Enzo45s** a.k.a. **the_delta_machine**, 2027. Version **1.1**.

**No game data is included and no ROM is distributed.** You build the ROM yourself
from your own copy of the game. This project is not affiliated with or endorsed by
the owners of Death Rally.

## What works

- The single player game: championship, shop, underground market, rankings, Hall of Fame,
  intro and both ending videos
- Music and sound effects, mixed on the RSP with libdragon's mixer
- Saves and settings in cartridge SRAM
- Remappable controls and adjustable screen size for CRT televisions

Multiplayer is not available.

## Requirements

- A Nintendo 64 **with the Expansion Pak** and a flashcart supporting 256 Kbit SRAM,
  or an accurate emulator such as [ares](https://ares-emu.net/)
- To build: the libdragon toolchain and SDK, **preview** branch
- The data files of the freeware Windows release of Death Rally

## Building

1. Copy the game files into `n64/filesystem/`, keeping the names in upper case:

       n64/filesystem/
       |-- CDROM.INI          (already in the repository)
       |-- ENGINE.BPA
       |-- IBFILES.BPA
       |-- MENU.BPA
       |-- MUSICS.BPA
       |-- TR0.BPA ... TR9.BPA
       `-- CINEM/
           |-- SANIM.HAF
           |-- ENDANI.HAF
           `-- ENDANI0.HAF

2. With `N64_INST` pointing to your libdragon installation:

       make -f Makefile.n64

The result is `drally.z64`. Do not share it: it contains the game data.

## Controls

The race buttons can be changed in **Configure > Configure Controls**. Defaults:

| Button | In a race | In the menus |
|---|---|---|
| Stick / D-Pad | Steer | Move |
| A | Accelerate | Confirm |
| B | Brake | Back |
| Z | Machine gun | |
| R | Turbo | |
| L | Drop mine | |
| C-Down | Horn | |
| C-Up | Toggle status bar | |
| Start | Abort race window | Confirm |
| C-Left / C-Right | | Quick save / quick load (shop) |

- **Name entry:** C-Up / C-Down pick a letter, C-Right adds one, C-Left deletes.
- **Abort a race:** press Start, then hold L + R + B. A or Start resumes.

## Hidden features

| When | Buttons | Effect |
|---|---|---|
| At power on | hold Z | File and save check screen (also shown if something is wrong) |
| Abort race window | L + R + C-Up | Frame rate, timings and memory |
| Abort race window | L + R + C-Left | Sampling profiler |
| Abort race window | L + R + Z | Diagnostic screen (stops the game) |

## Repository layout

- `n64/platform/` - video, audio, input, files and saves for N64
- `n64/compat/` - the small SDL2 subset the engine expects
- everything else - the dRally engine, with endianness, alignment, memory and console fixes

A report on how the port was made: [docs/REPORT.md](docs/REPORT.md).

## Credits and license

- [dRally](https://github.com/urxp/dRally) by urxp and contributors
- [libdragon](https://github.com/DragonMinded/libdragon) by its authors
- Death Rally by Remedy Entertainment, published by Apogee and GT Interactive

The source code is under the MIT license, see [LICENSE](LICENSE). The license covers the
code only, not Death Rally's data, name or artwork.
