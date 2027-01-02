# make core | web        SPDX-License-Identifier: GPL-3.0-or-later
# core: a libretro core for RetroArch.  web: needs Emscripten (emcc).
CC ?= cc
OUT ?= build
OPT ?= -O2
SO ?= so
L := core/src/drivers/libretro/libretro-common
DEF := -MMD -D__LIBRETRO__ -DPATH_MAX=1024 -DFCEU_VERSION_NUMERIC=9901 -DFRONTEND_SUPPORTS_RGB888 -DINLINE=inline -DHAVE_STDINT_H -DNDEBUG -DPLAYER_NO_CF -w -ffunction-sections -fdata-sections -fno-strict-aliasing -Icore/src -Icore/src/drivers/libretro -I$(L)/include
SRC := $(addprefix core/,$(shell cat core/files.txt))
OBJ := $(SRC:%.c=$(OUT)/%.o)
GC ?= -Wl,--gc-sections
.PHONY: core web clean
core: $(OUT)/cartridge_player_libretro.$(SO)
web: CFLAGS += -msimd128	# eight dots at once; browsers since 2021 (Safari since 2023)
web: $(OUT)/player.js
$(OUT)/core/%.o: core/%.c core/src/ines.h
	@mkdir -p $(@D)
	$(CC) $(OPT) $(PIC) $(DEF) $(CFLAGS) -c $< -o $@
$(OUT)/host.o: host/host.c host/host.h
	@mkdir -p $(@D)
	$(CC) $(OPT) $(DEF) $(CFLAGS) -c $< -o $@
$(OUT)/cartridge_player_libretro.$(SO): PIC = -fPIC
$(OUT)/cartridge_player_libretro.$(SO): $(OBJ)
	$(CC) -shared $(OPT) $(CFLAGS) -o $@ $^ $(GC) $(CORE_LDFLAGS) -lm
$(OUT)/player.js: $(OBJ) $(OUT)/host.o
	$(CC) $(OPT) -o $@ $^ -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=makePlayer -sENVIRONMENT=web,node -sINITIAL_MEMORY=64MB -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 -sEXPORTED_FUNCTIONS=_host_open,_host_run,_host_reset,_host_picture,_host_sound,_host_sounds,_host_error,_host_mapper,_host_saves,_host_state_size,_host_state_get,_host_state_put,_malloc,_free -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8,HEAP16
-include $(OBJ:.o=.d)
clean:
	rm -rf $(OUT)
