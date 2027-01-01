#!/bin/sh
# Libretro core for Windows and macOS, made on any computer with Zig (python3 -m ziglang or zig):  Libretro/build-other.sh windows|macos-x64|macos-arm64 [desktop] [jobs]
# SPDX-License-Identifier: GPL-3.0-or-later
set -e; cd "$(dirname "$0")/.."; ZIG="${ZIG:-python3 -m ziglang}"
case "$1" in
	windows) T=x86_64-windows-gnu; N=mesence_nfx_libretro.dll; X="-D_WIN32_WINNT=0x0A00 -DWIN32_LEAN_AND_MEAN -DNOMINMAX"; L="-lws2_32 -lwinmm -lole32 -loleaut32 -s"; LUASKIP="Lua/serial.c Lua/unixstream.c Lua/unixdgram.c Lua/unix.c Lua/usocket.c";;
	macos-x64) T=x86_64-macos.11.0; N=mesence_nfx_libretro-x64.dylib; X=; L="-Wl,-dead_strip";;
	macos-arm64) T=aarch64-macos.11.0; N=mesence_nfx_libretro-arm64.dylib; X=; L="-Wl,-dead_strip";;
	*) echo "windows, macos-x64 or macos-arm64"; exit 1;;
esac
O=obj.libretro-$1
if [ "$2" = desktop ]; then	touch InteropDLL/EmuApiWrapper.cpp; # MesenCore for the desktop program
	case "$1" in windows) exec make -k -j"${3:-4}" desktoplib DTNAME=MesenCore.dll DTEXTRASRC="$(echo Windows/*.cpp)" DTEXTRA="-idirafter Windows/mingw" LRFOLDER=$O CXX="$ZIG c++ -target $T" CC="$ZIG cc -target $T" LREXTRA="$X" LRSKIP="$LUASKIP" DTLINK="-ldinput8 -lxinput9_1_0 -ld3d11 -ldxgi -ld3dcompiler_47 -ldxguid -ldsound -lwinmm -lws2_32 -lole32 -loleaut32 -luuid -lgdi32 -luser32 -lshell32 -s";; esac
	echo "only for windows so far"; exit 1
fi
exec make -k -j"${2:-4}" libretro LRNAME=$N LRFOLDER=$O CXX="$ZIG c++ -target $T" CC="$ZIG cc -target $T" LREXTRA="$X" LRLINK="$L" LRSKIP="$LUASKIP"
