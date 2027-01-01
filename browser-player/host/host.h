/* host.h : see host.c.   SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef HOST_H
#define HOST_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HOST_FPS (39375000.0 / 655171.0)	/* pictures a second of the American console */
#define HOST_RATE 48000
/* buttons, bits: B 0, SELECT 2, START 3, UP 4, DOWN 5, LEFT 6, RIGHT 7, A 8 */
int host_mapper(const uint8_t *d, unsigned n);	/* the cartridge's number, -1: no NES 2.0 file */
int host_knows(int mapper);
int host_open(const uint8_t *d, unsigned n);	/* the file is copied; 0: refused, host_error() says why */
const char *host_error(void);
void host_close(void);
void host_run(unsigned pad1, unsigned pad2);
void host_reset(void);			/* a short RESET: only the processor of the console starts again, the cartridge keeps everything (OpenFirmware's option "RESET restarts game") */
/* the game's own save: the raw bytes of the save memory, the same as OpenFirmware's .srm and other emulators' .sav.  0: this game has none.  The memory may be read and written at any time between two pictures */
unsigned host_saves(uint8_t **p);
/* a saved state of the whole machine; only for the same game file */
unsigned host_state_size(void); int host_state_get(uint8_t *d, unsigned n); int host_state_put(const uint8_t *d, unsigned n);	/* 0: refused, host_error() says why */
uint32_t *host_picture(void);			/* 256 x 240, HOST_PIXEL */
int16_t *host_sound(void); int host_sounds(void);	/* pairs left, right */
#ifdef __EMSCRIPTEN__
#define HOST_PIXEL(v) (0xFF000000u | ((v) & 0xFF) << 16 | ((v) & 0xFF00) | ((v) >> 16 & 0xFF))	/* bytes R G B A, as a canvas wants them */
#else
#define HOST_PIXEL(v) (0xFF000000u | (v))
#endif
#ifdef __cplusplus
}
#endif
#endif
