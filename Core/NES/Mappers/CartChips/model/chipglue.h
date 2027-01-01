/* chipglue.h : what CartChips.cpp needs of the chip models.  SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct cc_piece { const char *name; void *data; uint32_t size; } cc_piece;
typedef struct cc_host { void *me; void (*prg)(void *me, int slot, int bank); void (*chr)(void *me, int bank); void (*irq)(void *me, int on); } cc_host;	/* what the models ask of the emulator */
int cc_knows(int mapper);
int cc_boot(const cc_host *h, int mapper, int battery, int byte10, uint8_t *prg, uint32_t prg_size, uint8_t *chr, uint32_t chr_size);	/* like power-on; 0: unknown chip */
const cc_piece *cc_pieces(int *n);	/* everything that belongs into a saved state */
void cc_loaded(void);			/* after the pieces were put back */
uint8_t *cc_save(uint32_t *n);		/* the game's own save, or 0 */
uint8_t cc_read(uint32_t a, uint8_t bus); void cc_write(uint32_t a, uint8_t v);
void cc_console(int line, uint8_t ctrl, uint8_t mask, uint8_t finex, uint64_t cycle);	/* tells the state of the console before the calls below */
void cc_clock(void);			/* every processor cycle */
void cc_line(int drawing);		/* dot 337 of the lines -1 to 239; then -1 when the picture is over */
uint8_t cc_chr_read(uint32_t a);	/* the picture bank as set */
uint8_t cc_port_read(uint32_t a); void cc_port_write(uint32_t a, uint8_t v);	/* $2007 below $2000 */
int cc_tile(int line, int x, uint32_t v, int *palette, uint8_t *p0, uint8_t *p1);	/* 1: the chip answered or may have */
int cc_sprite(int nth, uint8_t *p0, uint8_t *p1); void cc_sprites_done(int count);
const char *chip_note_next(int *times);	/* a warning for the log, or 0 (common10.c) */
int cc_sample(void);			/* one of 195,312.5 a second, -8192 to 8191 */
#ifdef __cplusplus
}
#endif
