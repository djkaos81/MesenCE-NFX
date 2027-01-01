#!/bin/sh
# The Linux desktop program as one file that needs no .NET on the PC (it needs SDL2): the .NET SDK 10 and clang.  "make" gives the ordinary one.
# SPDX-License-Identifier: GPL-3.0-or-later
set -e; cd "$(dirname "$0")/.."; touch InteropDLL/EmuApiWrapper.cpp; make -j"${1:-4}" core; B=bin/linux-x64/Release; mkdir -p $B/Dependencies; cp InteropDLL/obj.linux-x64/MesenCore.so $B/; rm -f UI/Dependencies.zip
export DOTNET_CLI_TELEMETRY_OPTOUT=1 AVALONIA_TELEMETRY_OPTOUT=1
P="-c Release -r linux-x64 -p:SolutionDir=.. -p:OptimizeUi=true -p:SelfContained=true -p:PublishSingleFile=true -p:EnableCompressionInSingleFile=true -p:DebugType=none"
cd UI; dotnet publish $P; rm -f Dependencies.zip; dotnet publish $P	# the first run fetches the libraries that the second one packs
cp ../$B/linux-x64/publish/Mesen ../MesenCE-NFX
