# Building the released files of MesenCE-NFX 1.0.1
MesenCE-NFX is made from **MesenCE**, commit ab091ea0c81e333029142c72c994cb9f33abb668 (27 December 2026, github.com/nesdev-org/MesenCE), and was **changed by djkaos81 in December 2026 and January 2027**: the six NFX chips (`Core/NES/Mappers/CartChips` and the lines that call them), the libretro core (`Libretro`), an own name, icon and settings folder, saves written two seconds after a change, a start on computers without a sound device, builds with clang and Zig on Linux, and since 1.0.1 a sound output on Linux that recovers gently (`Sdl/SdlSoundManager.cpp`). `diff` against that commit shows every change. Left out of the source, because the programs do not need them: `.github` (the original project's automatic builds), its `CONTRIBUTING.md` and `SteamOS.md`, and the Satellaview broadcast data.

This source: https://github.com/djkaos81/MesenCE-NFX

All released files were built on Ubuntu 24.04 with clang 18.1.3, GNU make, SDL2 (libsdl2-dev), the .NET SDK 10.0.116 and Zig 0.17.1. The .NET libraries come from nuget.org in the versions named in `UI/UI.csproj`. Run one build after the other, in this folder:

| File | Command |
|---|---|
| `MesenCE-NFX` (Linux) | `sh Libretro/ui-linux.sh` |
| `MesenCE-NFX.exe` (Windows) | `sh Libretro/build-other.sh windows desktop` and then `sh Libretro/ui-windows.sh` |
| `mesence_nfx_libretro.so` (Linux) | `make libretro` |
| `mesence_nfx_libretro.dll` (Windows) | `sh Libretro/build-other.sh windows` |
| `mesence_nfx_libretro-x64.dylib`, `-arm64.dylib` (macOS) | `sh Libretro/build-other.sh macos-x64`, `macos-arm64` |

Zig is taken as `python3 -m ziglang` (`pip install ziglang==0.17.1`), or as `ZIG=zig`. The Windows program needs Microsoft's .NET 10 Desktop Runtime (x64) on the PC; the Linux one brings the .NET runtime, which is under the MIT license there.

`Libretro/nes.profdata` tells the compiler which parts of the NES code are used most; only the Linux program uses it. It was measured while games were playing and holds only counters. The build works without it, but the program is slower then. To measure again: build with `NESPROFILE=make`, play, then `llvm-profdata merge -o Libretro/nes.profdata *.profraw`.
