/* chipstate.h : what a cartridge chip hands to a saved state of the emulator, and the memory of the games' own saves.
   KEEP names one thing of the chip; the names are fixed, so that a state survives a new version of the program as long as the size of the thing stays.
   No pointers go into a state: a structure with a pointer is given in the parts before and behind it (KEEPFROM), and the board sets the pointer again;
   a union with a 64-bit number gives the pointer the same room on every computer, so that the state of a PC also fits the browser.
   SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef CHIPSTATE_H
#define CHIPSTATE_H
#include <stddef.h>
#include "../state.h"
#define KEEP(name, v) AddExState(&(v), sizeof(v), 0, name)
#define KEEPRAM(name, p, n) AddExState(p, n, 0, name)
#define KEEPCHR() AddExState(CHRptr[0], CHRsize[0], 0, "CHRR")	/* the picture memory: filled from the file, but every one of our chips can write to it */
#define KEEPTO(name, s, last_member) AddExState(&(s), (uint32_t)offsetof(__typeof__(s), last_member), 0, name)		/* from the beginning up to, not with, that member */
#define KEEPFROM(name, s, member) AddExState((uint8_t *)&(s) + offsetof(__typeof__(s), member), (uint32_t)(sizeof(s) - offsetof(__typeof__(s), member)), 0, name)
extern void (*GameStateRestore)(int version);
/* the games' own saves: the first bytes of the 64 KB of work memory, as many as the file's header declares (NES 2.0, byte 10, upper half), else 8 KB; only if the header has the battery bit (byte 6, bit 1). OpenFirmware does the same */
int chip_saves(CartInfo *info, uint8_t *ram);	/* returns how many bytes; tells the emulator where they lie */
int chip_window(int v);			/* the value written to $5F3A: $A0 the saves for reading only -> 8, $A8 for reading and writing -> 24, $A1 to $A7 a work bank -> 1 to 7, all others closed -> 0 (phase4/saves/SAVE-DESIGN.md, draft) */
int chip_final(const CartInfo *info);	/* 1: the common rules of phase IV; all files the public program takes */
void chip_common(void);			/* common10.c; does nothing for the older chips */
void m6_keep(void);
extern int chip_chance;		/* 1 (test cores): tables, factors and work banks hold chance contents after power-on, which the specification allows; 0 (cores for players): they hold 0 */
void chip_fill(void *p, uint32_t n);	/* chance contents, or 0 */
enum { CN_LINE, CN_LATE, CN_LIST, CN_CORNERS, CN_LOAD, CN_RECORDS, CN_BUSY, CN_WORD, CN_NEAR, CN_STOP, CN_MIDDLE, CN_SCROLL, CN_SLOW, CN_PIECES, CN_EARLY, CN_FIGURES, CN_WALLS, CN_PARTS, CN_DEEP, CN_ROOM, CN_READ, CN_KINDS = 24 };
extern int chip_notes[CN_KINDS]; extern const char *const chip_note_text[CN_KINDS]; void chip_note(int what, int n);	/* common10.c */
const char *chip_note_next(int *times); void chip_note_reset(void);
#endif
