# Browser player and test core of the NFX games
Plays the games of the NFX NES Enhancement Chip Family in a web browser. The games use cartridge chips of their own (mappers 716, 734, 740, 746, 747, 753; my own choice of numbers, not assigned officially), which ordinary emulators do not know. This program knows only these chips and refuses all other files. For playing on a PC there is MesenCE-NFX.

Source of this player and of MesenCE-NFX: https://github.com/djkaos81/MesenCE-NFX. NFX Doom: https://github.com/djkaos81/nfx-doom. For everything else see the repository of MesenCE-NFX.

It is made from **FCEUmm** (libretro-fceumm, commit e13f3b02101e8e2a73633dd4f86c5a2ee2def8df). I changed it in December 2026 and January 2027: CHANGES.md. This is not an official version of FCEUmm, and its authors have nothing to do with it. My changes to FCEUmm and the web page were directed and tested by me, djkaos81, and made with Claude, an AI by Anthropic.

| Folder | What | License |
|---|---|---|
| `core/` | the needed files of FCEUmm, with my chips in `core/src/boards/` | GPL-2.0-or-later, some of my files GPL-3.0-or-later; `core/src/drivers/libretro/libretro-common` MIT |
| `host/`, `web/` | the program around it | GPL-3.0-or-later |

The whole is GPL-3.0-or-later (COPYING), without any warranty. Credit: djkaos81; FCEUmm and its authors (core/Authors).

## Build
- **Browser:** Emscripten: `make web CC=emcc OUT=build-web`, then `python3 web/build.py build-web/player.js GAMES/games.json games.html`. The player needs a browser from 2021 or newer (Safari: 2023), because it works on eight dots at once (WebAssembly SIMD).
- **Libretro core** (used for comparisons): `make core`.
