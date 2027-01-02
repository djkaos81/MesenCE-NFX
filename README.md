<p align="center"><picture>
<source media="(prefers-color-scheme: dark)" srcset="nfx-pictures/nfx-logo-dark.svg" />
<img width="280" alt="NFX, NES Enhancement Chip Family" src="nfx-pictures/nfx-logo-light.svg" />
</picture></p>

# MesenCE-NFX
An independent fork of [MesenCE](https://github.com/nesdev-org/MesenCE), not made or supported by its authors. It plays NFX Doom and other games for the NFX NES Enhancement Chip Family without the cartridge: on Windows, on Linux, and as a core for RetroArch. The other systems of MesenCE are still in it, without the broadcast data for the Satellaview.

My changes to MesenCE were directed and tested by me, djkaos81, and made with Claude, an AI by Anthropic.

**Please report faults here, never to the MesenCE project.** Please don't offer parts of this fork to it either: MesenCE asks for code under the MIT license, and my changes are under the GPL.

## Download
On the [releases page](../../releases). Each package holds a READ-ME.txt with the keys and the place of the saved games.

| File | For |
|---|---|
| `MesenCE-NFX-1.0.1-windows-x64.zip` | Windows 10 and 11, 64-bit. Needs Microsoft's free .NET 10 Desktop Runtime (x64); the program offers the download if it is missing |
| `MesenCE-NFX-1.0.1-linux-x64.tar.gz` | Linux on a 64-bit PC, from late 2023 or newer (glibc 2.38) |
| `MesenCE-NFX-1.0.1-retroarch.zip` | core for RetroArch: Linux, Windows, macOS |
| `NFX-player-1.0.1-no-games.html` | a page for Chrome or Edge that opens a game file |

No games are in them. A test version of 1.0.1 was played on a real Linux PC (CachyOS). The released 1.0.1 was tested under Wine and in an Arch Linux container; an earlier test version ran on a real Windows PC. The RetroArch cores of 1.0.1 were not tried in RetroArch yet; an earlier Linux version ran there. Never tried: gamepads, anything on a Mac. There is no desktop program for the Mac. The programs are not signed, so Windows may warn.

## New in 1.0.1
Fewer gaps in the sound of the polygon games on slower computers, above all on Linux laptops. The full list is in [CHANGES-NFX.md](CHANGES-NFX.md). Settings, keys and saved games stay as they are. Save states of 1.0.0 work too.

## Where the rest is
- **NFX Doom, the ROM builder:** https://github.com/djkaos81/nfx-doom
- **This repository:** https://github.com/djkaos81/MesenCE-NFX

The chips for the cartridge and eight games made for them come later in a repository of their own, NFX NES Enhancement Chips.

## What was added
The six chips in `Core/NES/Mappers/CartChips`:

| Chip | Description | Mapper |
|---|---|---|
| NX-2D | Enhanced 2D Graphics Processor | 747 |
| NX-SS | Super Scaler Graphics Processor | 746 |
| NX-3D | High-Speed Polygon Processor | 734 |
| NX-3DZ | Depth-Buffered Polygon Processor | 740 |
| NX-RAY | Textured Raycasting Processor | 716 |
| NX-FPS | Sector-Based 3D Graphics Processor | 753 |
| NX-AUDIO | 16-Voice Wavetable Synthesizer | part of all six |

The mapper numbers are my own choice, not an official assignment. Also new: a libretro core in `Libretro`. Settings and saves have their own folder, and the program does not look for updates.

Changed by djkaos81 in December 2026 and January 2027, from MesenCE commit ab091ea0. All changes and how the released files are built: [BUILD-NFX.md](BUILD-NFX.md).

The small player for web browsers is a program of its own, made from FCEUmm: folder `browser-player` of the repository, or the archive `NFX-browser-player-1.0.1-source.tar.gz`.

## License
The fork as a whole is under the GPL, version 3 or later, without any warranty: [LICENSE](LICENSE). The chip models in `CartChips/model` are partly under the GPL, version 2 or later. Mesen and MesenCE are the work of Sour and the MesenCE contributors. The notices of all outside parts are in `THIRD-PARTY-NOTICES.txt` in every package.

What follows is the text of MesenCE. Left out are its download links, its rules for contributions and its guide for SteamOS, which belong to the original program.

---

# Mesen Community Edition

Mesen is a multi-system emulator for Windows, Linux, and macOS. It supports NES, SNES, Game Boy (GB/SGB/GBC), Game Boy Advance, PC Engine, SMS/Game Gear, and WonderSwan (WS/WSC).

This is a community-managed fork, created to maintain and expand this emulator into the future.

## Compiling

See [COMPILING.md](COMPILING.md)

## License

Mesen is available under the GPL V3 license.  Full text here: <http://www.gnu.org/licenses/gpl-3.0.en.html>

Copyright (C) 2014-2026 Sour, 2026 contributors

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
