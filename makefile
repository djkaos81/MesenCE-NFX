#Both clang & gcc work, but clang produces faster code
#.NET 10 SDK is required to build.
#SDL2 (.so/.dylib only) is required for audio.
#Run "make" to build, "make run" to run

UNAME_S := $(shell uname -s)
comma := ,

MESENFLAGS=

ifeq ($(USE_GCC),true)
	CXX := g++
	CC := gcc
	PROFILE_GEN_FLAG := -fprofile-generate
	PROFILE_USE_FLAG := -fprofile-use
else
	CXX := clang++
	CC := clang
	ifeq ($(UNAME_S),Linux)
		MESENFLAGS += -Werror -Wno-undefined-inline -Wno-return-type-c-linkage
	endif
	PROFILE_GEN_FLAG := -fprofile-instr-generate=$(CURDIR)/PGOHelper/pgo.profraw
	PROFILE_USE_FLAG := -fprofile-instr-use=$(CURDIR)/PGOHelper/pgo.profdata
endif

LINKCHECKUNRESOLVED := -Wl,-z,defs

LINKOPTIONS :=
MESENOS :=

ifeq ($(UNAME_S),Linux)
	MESENOS := linux
	SHAREDLIB := MesenCore.so
endif

ifeq ($(UNAME_S),Darwin)
	MESENOS := osx
	SHAREDLIB := MesenCore.dylib
	LTO := false
	STATICLINK := false
	LINKCHECKUNRESOLVED :=
endif

MESENFLAGS += -m64

MACHINE := $(shell uname -m)
ifeq ($(MACHINE),x86_64)
	MESENPLATFORM := $(MESENOS)-x64
endif
ifneq ($(filter %86,$(MACHINE)),)
	MESENPLATFORM := $(MESENOS)-x64
endif
# TODO: this returns `aarch64` on one of my machines...
ifneq ($(filter arm%,$(MACHINE)),)
	MESENPLATFORM := $(MESENOS)-arm64
endif
ifeq ($(MACHINE),aarch64)
	MESENPLATFORM := $(MESENOS)-arm64
	ifeq ($(USE_GCC),true)
		#don't set -m64 on arm64 for gcc (unrecognized option)
		MESENFLAGS=
	endif
endif

DEBUG ?= 0

ifeq ($(DEBUG),0)
	MESENFLAGS += -O3
	ifneq ($(LTO),false)
		MESENFLAGS += -DHAVE_LTO
		ifneq ($(USE_GCC),true)
			MESENFLAGS += -flto=thin
		else
			MESENFLAGS += -flto=auto
		endif
	endif
else
	MESENFLAGS += -O0 -g
	# Note: if compiling with a sanitizer, you will likely need to `LD_PRELOAD` the library `libMesenCore.so` will be linked against.
	ifneq ($(SANITIZER),)
		ifeq ($(SANITIZER),address)
			# Currently, `-fsanitize=address` is not supported together with `-fsanitize=thread`
			MESENFLAGS += -fsanitize=address
		else ifeq ($(SANITIZER),thread)
			# Currently, `-fsanitize=address` is not supported together with `-fsanitize=thread`
			MESENFLAGS += -fsanitize=thread
		else
$(warning Unrecognised $$(SANITIZER) value: $(SANITIZER))
		endif
		# `-Wl,-z,defs` is incompatible with the sanitizers in a shared lib, unless the sanitizer libs are linked dynamically; hence `-shared-libsan` (not the default for Clang).
		# It seems impossible to link dynamically against two sanitizers at the same time, but that might be a Clang limitation.
		ifneq ($(USE_GCC),true)
			MESENFLAGS += -shared-libsan
		endif
	endif
endif

ifeq ($(PGO),profile)
	MESENFLAGS += ${PROFILE_GEN_FLAG}
endif

ifeq ($(PGO),optimize)
	MESENFLAGS += ${PROFILE_USE_FLAG}
endif

ifneq ($(STATICLINK),false)
	LINKOPTIONS += -static-libgcc -static-libstdc++ -Wl,--export-dynamic,--exclude-libs=libstdc++.a
endif

ifeq ($(MESENOS),osx)
	LINKOPTIONS += -framework Foundation -framework Cocoa -framework GameController -framework CoreHaptics -Wl,-rpath,/opt/local/lib
endif

CXXFLAGS = -fPIC -Wall --std=c++17 $(MESENFLAGS) -I $(realpath ./) -I $(realpath ./Core) -I $(realpath ./Utilities) -I $(realpath ./Sdl) -I $(realpath ./Linux) -I $(realpath ./MacOS)
OBJCXXFLAGS = $(CXXFLAGS)
CFLAGS = -fPIC -Wall $(MESENFLAGS)

OBJFOLDER := obj.$(MESENPLATFORM)
DEBUGFOLDER := bin/$(MESENPLATFORM)/Debug
RELEASEFOLDER := bin/$(MESENPLATFORM)/Release
ifeq ($(DEBUG), 0)
	OUTFOLDER = $(RELEASEFOLDER)
	BUILD_TYPE := Release
	OPTIMIZEUI := -p:OptimizeUi=true
else
	OUTFOLDER = $(DEBUGFOLDER)
	BUILD_TYPE := Debug
	OPTIMIZEUI :=
endif


ifeq ($(USE_AOT),true)
	PUBLISHFLAGS ?=  -r $(MESENPLATFORM) -p:PublishSingleFile=false -p:PublishAot=true -p:SelfContained=true
else
	PUBLISHFLAGS ?=  -r $(MESENPLATFORM) --no-self-contained -p:PublishSingleFile=true
endif


CORESRC := $(shell find Core -name '*.cpp')
COREOBJ := $(CORESRC:.cpp=.o)

UTILSRC := $(shell find Utilities -name '*.cpp' -o -name '*.c')
UTILOBJ := $(addsuffix .o,$(basename $(UTILSRC)))

SDLSRC := $(shell find Sdl -name '*.cpp')
SDLOBJ := $(SDLSRC:.cpp=.o)

SEVENZIPSRC := $(shell find SevenZip -name '*.c')
SEVENZIPOBJ := $(SEVENZIPSRC:.c=.o)

#Models of the enhancement chips for the EverDrive N8 (shared with the project's test core)
CHIPSRC := $(shell find Core/NES/Mappers/CartChips -name '*.c')
CHIPOBJ := $(CHIPSRC:.c=.o)
$(CHIPOBJ): CFLAGS += -std=gnu11 -w -fno-strict-aliasing -MMD

LUASRC := $(shell find Lua -name '*.c')
LUAOBJ := $(LUASRC:.c=.o)

ifeq ($(MESENOS),linux)
	LINUXSRC := $(shell find Linux -name '*.cpp')	
else
	LINUXSRC :=
endif
LINUXOBJ := $(LINUXSRC:.cpp=.o)

ifeq ($(MESENOS),osx)
	MACOSSRC := $(shell find MacOS -name '*.mm')	
else
	MACOSSRC :=
endif
MACOSOBJ := $(MACOSSRC:.mm=.o)

DLLSRC := $(shell find InteropDLL -name '*.cpp')
DLLOBJ := $(DLLSRC:.cpp=.o)

ifeq ($(SYSTEM_LIBEVDEV), true)
	LIBEVDEVLIB := $(shell pkg-config --libs libevdev)
	LIBEVDEVINC := $(shell pkg-config --cflags libevdev)
else
	LIBEVDEVSRC := $(shell find Linux/libevdev -name '*.c')
	LIBEVDEVOBJ := $(LIBEVDEVSRC:.c=.o)
	LIBEVDEVINC := -I../
endif

FSLIB := -lstdc++fs

ifeq ($(MESENOS),osx)
	LIBEVDEVOBJ := 
	LIBEVDEVINC := 
	LIBEVDEVSRC := 
	FSLIB := 
	ifeq ($(USE_AOT),true)
		PUBLISHFLAGS := -t:BundleApp -p:UseAppHost=true -p:RuntimeIdentifier=$(MESENPLATFORM) -p:PublishSingleFile=false -p:PublishAot=true -p:SelfContained=true
	else
		PUBLISHFLAGS := -t:BundleApp -p:UseAppHost=true -p:RuntimeIdentifier=$(MESENPLATFORM) -p:SelfContained=true -p:PublishSingleFile=false -p:PublishReadyToRun=false
	endif
endif

all: ui

ui: InteropDLL/$(OBJFOLDER)/$(SHAREDLIB)
	mkdir -p $(OUTFOLDER)/Dependencies
	rm -fr $(OUTFOLDER)/Dependencies/*
	cp InteropDLL/$(OBJFOLDER)/$(SHAREDLIB) $(OUTFOLDER)/$(SHAREDLIB)
	#Called twice because the first call copies native libraries to the bin folder which need to be included in Dependencies.zip
	#Don't run with AOT flags the first time to reduce build duration
	cd UI && dotnet publish -c $(BUILD_TYPE) $(OPTIMIZEUI) -r $(MESENPLATFORM)
	cd UI && dotnet publish -c $(BUILD_TYPE) $(OPTIMIZEUI) $(PUBLISHFLAGS)

core: InteropDLL/$(OBJFOLDER)/$(SHAREDLIB)

#Libretro core (RetroArch): the same source without the interface, NES only, needs neither .NET nor SDL
LRFOLDER := obj.libretro
LRNAME ?= mesence_nfx_libretro$(if $(filter osx,$(MESENOS)),.dylib,.so)
LRSRC := Libretro/libretro.cpp $(CORESRC) $(filter %.cpp,$(UTILSRC))
LRSKIP ?= Lua/wsocket.c
LRCSRC := $(CHIPSRC) $(filter-out $(LRSKIP),$(LUASRC)) $(SEVENZIPSRC) $(filter %.c,$(UTILSRC))
LROBJ := $(LRSRC:%.cpp=$(LRFOLDER)/%.o) $(LRCSRC:%.c=$(LRFOLDER)/%.o)
LRFLAGS := -fPIC -O3 -DMESEN_NES_ONLY -fvisibility=hidden -ffunction-sections -fdata-sections -MMD -I. -ICore -IUtilities $(LREXTRA)
LRLINK ?= $(if $(filter osx,$(MESENOS)),-Wl$(comma)-dead_strip,-Wl$(comma)--gc-sections -Wl$(comma)-z$(comma)defs -Wl$(comma)--version-script=Libretro/link.T -static-libstdc++ -static-libgcc)

.PHONY: libretro
libretro: $(LRNAME)

$(LRNAME): $(LROBJ)
	$(CXX) -shared -O3 $(LREXTRA) -o $@ $(LROBJ) $(LRLINK) -pthread

$(LRFOLDER)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) --std=c++17 $(LRFLAGS) -w -c $< -o $@

$(LRFOLDER)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) -std=gnu11 -fno-strict-aliasing $(LRFLAGS) -w -c $< -o $@

-include $(LROBJ:.o=.d)

#The library of the desktop program made with another compiler (Libretro/build-other.sh); shares its objects with the libretro core
DTNAME ?= $(SHAREDLIB)
DTSRC := $(shell find InteropDLL -name '*.cpp') $(DTEXTRASRC)
DTOBJ := $(filter-out %/Core/Shared/Emulator.o %/Libretro/libretro.o,$(LROBJ)) $(LRFOLDER)/desktop/Emulator.o $(DTSRC:%.cpp=$(LRFOLDER)/desktop/%.o)
DTFLAGS := $(filter-out -DMESEN_NES_ONLY,$(LRFLAGS)) $(DTEXTRA)

.PHONY: desktoplib
desktoplib: $(DTNAME)

$(DTNAME): $(DTOBJ)
	$(CXX) -shared -O3 -o $@ $(DTOBJ) $(DTLINK)

$(LRFOLDER)/desktop/Emulator.o: Core/Shared/Emulator.cpp
	@mkdir -p $(@D)
	$(CXX) --std=c++17 $(DTFLAGS) -w -c $< -o $@

$(LRFOLDER)/desktop/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) --std=c++17 $(DTFLAGS) -w -c $< -o $@

-include $(DTOBJ:.o=.d)

pgohelper: InteropDLL/$(OBJFOLDER)/$(SHAREDLIB)
	mkdir -p PGOHelper/$(OBJFOLDER) && cd PGOHelper/$(OBJFOLDER) && $(CXX) $(CXXFLAGS) $(LINKCHECKUNRESOLVED) -o pgohelper ../PGOHelper.cpp ../../bin/pgohelperlib.so -pthread $(FSLIB) $(LIBEVDEVLIB)

#Headers are followed, so that a change in one does not leave old objects behind
CXXFLAGS += -MMD
-include $(COREOBJ:.o=.d) $(CHIPOBJ:.o=.d) $(UTILOBJ:.o=.d) $(DLLOBJ:.o=.d) $(LINUXOBJ:.o=.d) $(SDLOBJ:.o=.d)

#What the NES part does most, measured while playing, so that the compiler can arrange it well. Only the NES part, or the other systems would become slower.
#To measure again: build with NESPROFILE=make, play, then: llvm-profdata merge -o Libretro/nes.profdata *.profraw
NESPROFILE ?= Libretro/nes.profdata
NESPROFFLAGS := $(if $(filter make,$(NESPROFILE)),-fprofile-instr-generate,$(if $(filter true,$(USE_GCC)),,$(if $(wildcard $(NESPROFILE)),-fprofile-instr-use=$(CURDIR)/$(NESPROFILE) -Wno-profile-instr-out-of-date -Wno-profile-instr-unprofiled)))
$(filter Core/NES/%,$(COREOBJ)): CXXFLAGS += $(NESPROFFLAGS)
$(CHIPOBJ): CFLAGS += $(NESPROFFLAGS)
ifeq ($(NESPROFILE),make)
	LINKOPTIONS += -fprofile-instr-generate
endif

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
	
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.mm
	$(CXX) $(OBJCXXFLAGS) -c $< -o $@

InteropDLL/$(OBJFOLDER)/$(SHAREDLIB): $(SEVENZIPOBJ) $(LUAOBJ) $(CHIPOBJ) $(UTILOBJ) $(COREOBJ) $(SDLOBJ) $(LIBEVDEVOBJ) $(LINUXOBJ) $(DLLOBJ) $(MACOSOBJ)
	mkdir -p bin
	mkdir -p InteropDLL/$(OBJFOLDER)
	$(CXX) $(CXXFLAGS) $(LINKOPTIONS) $(LINKCHECKUNRESOLVED) -shared -o $(SHAREDLIB) $(DLLOBJ) $(SEVENZIPOBJ) $(LUAOBJ) $(CHIPOBJ) $(LINUXOBJ) $(MACOSOBJ) $(LIBEVDEVOBJ) $(UTILOBJ) $(SDLOBJ) $(COREOBJ) -pthread $(FSLIB) $(LIBEVDEVLIB)
	cp $(SHAREDLIB) bin/pgohelperlib.so
	mv $(SHAREDLIB) InteropDLL/$(OBJFOLDER)

pgo:
	./buildPGO.sh

run:
	$(OUTFOLDER)/$(MESENPLATFORM)/publish/Mesen

clean:
	rm -r -f $(COREOBJ)
	rm -r -f $(CHIPOBJ)
	rm -r -f $(UTILOBJ)
	rm -r -f $(LINUXOBJ) $(LIBEVDEVOBJ)
	rm -r -f $(SDLOBJ)
	rm -r -f $(SEVENZIPOBJ)
	rm -r -f $(LUAOBJ)
	rm -r -f $(MACOSOBJ)
	rm -r -f $(DLLOBJ)
	rm -r -f $(OUTFOLDER)
