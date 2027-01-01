/* host.c : the small layer between the core (a libretro core, linked in) and the two programs that use it, desktop/main.c and web/.
   One picture at a time: host_run(buttons of player 1, of player 2) -> host_picture() and host_sound().   SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libretro.h"
#include "host.h"
#include "../core/src/boards/nfxnum.h"

static uint32_t pic_[256 * 240]; static int16_t snd_[8192 * 2]; static int sndn; static unsigned pad_[2]; static int ready, loaded; static uint8_t *rom_; static char err_[200];

static uint32_t sum_, len_; static int map_;
static uint32_t fnv(const uint8_t *d, unsigned n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *d++) * 16777619u; return h; }
static void logit(enum retro_log_level l, const char *f, ...) { va_list a; if (l < RETRO_LOG_ERROR) return; va_start(a, f); vsnprintf(err_, sizeof err_, f, a); va_end(a); }
static bool env(unsigned cmd, void *d) {
	switch (cmd) {
	case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return *(enum retro_pixel_format *)d == RETRO_PIXEL_FORMAT_XRGB8888;
	case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback *)d)->log = logit; return true;
	case RETRO_ENVIRONMENT_GET_VARIABLE: { struct retro_variable *v = d; v->value = 0; if (!strcmp(v->key, "fceumm_sndquality")) { v->value = "High"; return true; } return false; }
	case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)d = false; return true;
	}
	return false;
}
static void video(const void *d, unsigned w, unsigned h, size_t p) {	/* the core gives 256 x 240, or less when it cuts edges */
	unsigned y, x, dx, dy; if (!d) return; if (w > 256) w = 256; if (h > 240) h = 240; dx = (256 - w) / 2; dy = (240 - h) / 2;
	for (y = 0; y < h; y++) { const uint32_t *s = (const uint32_t *)((const uint8_t *)d + y * p); uint32_t *o = pic_ + (y + dy) * 256 + dx; for (x = 0; x < w; x++) o[x] = HOST_PIXEL(s[x]); }
}
static size_t sound(const int16_t *d, size_t n) { size_t k = n; if (k > (size_t)(8192 - sndn)) k = 8192 - sndn; memcpy(snd_ + 2 * sndn, d, k * 4); sndn += (int)k; return n; }
static void sound1(int16_t l, int16_t r) { int16_t q[2]; q[0] = l; q[1] = r; sound(q, 1); }
static void poll(void) { }
static int16_t input(unsigned port, unsigned dev, unsigned idx, unsigned id) { (void)idx; if (port > 1 || (dev & RETRO_DEVICE_MASK) != RETRO_DEVICE_JOYPAD) return 0; return id == RETRO_DEVICE_ID_JOYPAD_MASK ? (int16_t)pad_[port] : id < 16 ? pad_[port] >> id & 1 : 0; }

int host_mapper(const uint8_t *d, unsigned n) { return n < 16 || memcmp(d, "NES\x1a", 4) || (d[7] & 12) != 8 ? -1 : d[6] >> 4 | (d[7] & 0xF0) | (d[8] & 15) << 8; }
int host_knows(int m) { return nfx_public(m); }
const char *host_error(void) { return err_; }
void host_close(void) { if (loaded) { retro_unload_game(); loaded = 0; } free(rom_); rom_ = 0; }
int host_open(const uint8_t *d, unsigned n) {
	struct retro_game_info g; int m = host_mapper(d, n); unsigned need;
	if (m < 0) { strcpy(err_, "This is not one of our game files."); return 0; }
	if (nfx_refuses(m, d[10])) { strcpy(err_, nfx_refuses(m, d[10])); return 0; }
	if (!host_knows(m)) { snprintf(err_, sizeof err_, "This player only runs our own games. This file wants another cartridge (mapper %d).", m); return 0; }
	need = 16 + ((d[4] | (d[9] & 15) << 8) << 14) + ((d[5] | (d[9] & 0xF0) << 4) << 13); if (n < need) { strcpy(err_, "This game file is cut short. Please copy or download it again."); return 0; }
	host_close();
	if (!ready) { retro_set_environment(env); retro_set_video_refresh(video); retro_set_audio_sample(sound1); retro_set_audio_sample_batch(sound); retro_set_input_poll(poll); retro_set_input_state(input); retro_init(); ready = 1; }
	rom_ = malloc(n); if (!rom_) { strcpy(err_, "Not enough memory."); return 0; }
	memcpy(rom_, d, n); memset(&g, 0, sizeof g); g.path = "game.nes"; g.data = rom_; g.size = n; memset(pic_, 0, sizeof pic_); sndn = 0; err_[0] = 0;
	if (!retro_load_game(&g)) { if (!err_[0]) strcpy(err_, "The game could not be started."); free(rom_); rom_ = 0; return 0; }
	loaded = 1; map_ = m; len_ = n; sum_ = fnv(rom_, n); return m;
}
void host_run(unsigned a, unsigned b) { if (!loaded) return; pad_[0] = a; pad_[1] = b; sndn = 0; retro_run(); }
/* a state: "CARTSTA1", number of the cartridge chip, length and checksum of the game file, then what the core writes ("FCS" and named pieces, little end first) */
static void put4(uint8_t *d, uint32_t v) { d[0] = v; d[1] = v >> 8; d[2] = v >> 16; d[3] = v >> 24; }
static uint32_t get4(const uint8_t *d) { return d[0] | d[1] << 8 | d[2] << 16 | (uint32_t)d[3] << 24; }
unsigned host_saves(uint8_t **p) { unsigned n = loaded ? (unsigned)retro_get_memory_size(RETRO_MEMORY_SAVE_RAM) : 0; if (n) *p = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM); return n; }
unsigned host_state_size(void) { return loaded ? 20 + (unsigned)retro_serialize_size() : 0; }
int host_state_get(uint8_t *d, unsigned n) { if (!loaded || n != host_state_size()) return 0; memcpy(d, "CARTSTA1", 8); put4(d + 8, map_); put4(d + 12, len_); put4(d + 16, sum_); return retro_serialize(d + 20, n - 20); }
int host_state_put(const uint8_t *d, unsigned n) {
	uint8_t *was; int ok; unsigned k = host_state_size(); if (!loaded) return 0; if (n < 36 || memcmp(d, "CARTSTA1", 8)) { strcpy(err_, "This is not a saved state of this player."); return 0; }
	if (get4(d + 8) != (uint32_t)map_ || get4(d + 12) != len_ || get4(d + 16) != sum_) { strcpy(err_, "This state belongs to another game or another version of it."); return 0; }
	if (n != k) { strcpy(err_, "This state is damaged, or was made by another version of the player."); return 0; }
	was = malloc(k); if (!was || !host_state_get(was, k)) { free(was); return 0; } ok = retro_unserialize(d + 20, n - 20); if (!ok) { retro_unserialize(was + 20, k - 20); strcpy(err_, "This state is damaged."); } free(was); return ok;	/* a broken file must not leave a broken game */
}
void host_reset(void) { if (loaded) retro_reset(); }
uint32_t *host_picture(void) { return pic_; }
int16_t *host_sound(void) { return snd_; }
int host_sounds(void) { return sndn; }
