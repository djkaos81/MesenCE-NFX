#!/bin/sh
# The Windows desktop program made on Linux: MesenCore.dll (build-other.sh windows desktop) and the .NET SDK 10.  One file; it needs Microsoft's .NET 10 Runtime (x64) on the PC.
# The runtime is not packed in: Microsoft's build of it for Windows is under its own license (dotnet/core, license-information-windows.md), which does not go into one package with the GPL.
# SPDX-License-Identifier: GPL-3.0-or-later
set -e; cd "$(dirname "$0")/.."; B=bin/win-x64/Release; mkdir -p $B/Dependencies; cp MesenCore.dll $B/; rm -f UI/Dependencies.zip
export DOTNET_CLI_TELEMETRY_OPTOUT=1 AVALONIA_TELEMETRY_OPTOUT=1
P="-c Release -r win-x64 -p:SolutionDir=.. -p:OptimizeUi=true --self-contained false -p:PublishSingleFile=true -p:DebugType=none"
cd UI; dotnet publish $P; rm -f Dependencies.zip; dotnet publish $P	# the first run fetches the libraries that the second one packs
cp ../$B/win-x64/publish/Mesen.exe ../MesenCE-NFX.exe
