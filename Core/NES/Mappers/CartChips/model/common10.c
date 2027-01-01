/* common10.c : what the final chips have in common (phase4/interface/COMMON.md, version 1.0): identification, arithmetic port, line interrupt.
   It stands in front of a board of FCEUmm and is switched on by chip_common() at the end of the board's power-on; the board keeps its own registers and never sees the common ones.
   The 2D chip (747) has all this in its own board.  The feature bits are provisional until each chip's final build.  SPDX-License-Identifier: GPL-2.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
/* what would go wrong on the console and is easily missed here: counted for each kind, told by the host (host.c, libretro log, CartChips.cpp) */
__attribute__((visibility("default"))) int chip_notes[CN_KINDS]; void chip_note(int what, int n) { if (chip_notes[what] < 1 << 30) chip_notes[what] += n; }
__attribute__((visibility("default"))) const char *const chip_note_text[CN_KINDS] = {
	"more than 128 polygons touch one line: the chip leaves polygons out and COUNT_LATE and COUNT_LOST do not tell",
	"a line was not ready in time (COUNT_LATE): wrong dots on the console",
	"a list has more than 504 polygons: the chip never comes to its end, all that follows is missing",
	"a polygon has more than 15 corners after cutting: the chip leaves it out and no counter tells",
	"a picture was not loaded in time (COUNT_LOST): polygons are missing. Too many polygons sent, or places in the store become free too late",
	"more records than the chip can hold (COUNT_LOST): polygons are missing",
	"lists, camera or masks were written while the chip still works (DRAW_DONE = 0): the console shows another picture",
	"a word was written before the chip had taken the one before, which is lost (COUNT_LOST)",
	"the last record got its place after line 200: other pictures of this kind may lose polygons",
	"drawing was switched off before the chip had finished (COUNT_LOST): polygons are missing",
	"drawing was switched on in the middle of the picture: the chip takes that line for the first one",
	"the console's scroll ($2005, $2006) is not the one that the chip was told in its list: wrong tiles on the console, though not here",
	"too much to draw on one line (COUNT_LATE): the rest of its objects is missing",
	"more pieces of objects than the chip has room for or can read on a line (COUNT_LOST): parts of objects are missing",
	"a list was changed while the chip still works on it (bit 7 of $5F10): the console shows a mixture",
	"the figure unit was still at work (bit 6 of $5F10) when its memory, its list or $5F17 was written: wrong figures on the console, though not here",
	"finding the walls took longer than the pause between two pictures (COUNT_LATE): the first lines are wrong on the console, though not here",
	"the lists for pieces of wall are full: wrong pieces of wall",
	"the way through the tree of walls is longer than 23 nodes: wrong pictures on the console until the chip is loaded again",
	"more than 128 walls in sight (WALLS_LOST): walls are missing",
	"$2007 was used less than 5 cycles after a read of it: the chip takes the bank of the picture ($5F38), and a write is lost",
	"", "", ""};
extern CartInfo iNESCart; extern void (*chip_line)(int drawing);
#ifdef TESTCORE
__attribute__((visibility("default"))) int chip_chance = 1;	/* test cores: a forgotten start value shows at once.  The environment's CHIP_CHANCE=0 turns it off (tests, chance.py) */
#include <stdlib.h>
__attribute__((constructor)) static void chance_env(void) { const char *e = getenv("CHIP_CHANCE"); if (e) chip_chance = atoi(e); }
#else
__attribute__((visibility("default"))) int chip_chance = 0;	/* for players */
#endif
 static uint32_t dice_; static uint8_t dice(void) { dice_ ^= dice_ << 13; dice_ ^= dice_ >> 17; dice_ ^= dice_ << 5; return dice_ >> 11; }
void chip_fill(void *p, uint32_t n) { uint8_t *b = p; dice_ = 0x2545F491 ^ n; while (n--) *b++ = chip_chance ? dice() : 0; }
/* what no program may rely on: the chip's tables after power-on (common.md, sections 8 and 10), through its own registers, so every word has its right width */
static void chance(int kind) {
	static const struct { uint8_t kind, tab; uint16_t n; } K[] = { {47, 0, 512}, {47, 1, 128}, {47, 2, 2048}, {47, 3, 384}, {46, 0, 128}, {46, 1, 128}, {46, 2, 1024}, {46, 3, 512}, {46, 4, 128}, {46, 5, 8},
		{16, 0, 128}, {16, 1, 1024}, {16, 2, 128}, {16, 3, 256}, {16, 4, 512}, {16, 5, 64}, {16, 6, 2048}, {16, 7, 256}, {19, 0, 128}, {19, 1, 1024}, {19, 2, 512}, {19, 3, 512}, {19, 4, 64}, {19, 5, 4096} };
	#define PUT(a, v) GetWriteHandler(0x5F00 + (a))(0x5F00 + (a), v)
	int i, j, k; if (!chip_chance) return; dice_ = 0x2545F491;
	for (i = 0; i < (int)(sizeof K / sizeof *K); i++) if (K[i].kind == kind) { PUT(0x12, K[i].tab); PUT(0x13, 0); PUT(0x14, 0); for (j = 0; j < K[i].n; j++) { for (k = 0; k < 4; k++) PUT(0x15, dice()); PUT(0x16, dice()); } }
	if (kind == 47 && iNESCart.PRGRamSize == 65536) { PUT(0x12, 0); PUT(0x13, 255); PUT(0x14, 1); PUT(0x15, 0); PUT(0x16, 0); }	/* header byte 10 = $0A: made for build 4, which had no own x of the lines; word 511 must not switch it on */
	if (kind == 34 || kind == 40) {
		PUT(0x16, 0); PUT(0x17, 0); for (i = 0; i < 512; i++) { PUT(0x18, dice()); PUT(0x19, dice()); } PUT(0x16, 0); PUT(0x17, 0); for (i = 0; i < 64; i++) for (j = 0; j < 4; j++) PUT(0x1A + j, dice()); PUT(0x1E, dice()); PUT(0x1F, dice());
		PUT(0x3B, 0); for (i = 0; i < 256; i++) { PUT(0x31, dice()); PUT(0x35, dice()); }
		PUT(0x34, 0); for (i = 0; i < 236; i++) { PUT(0x31, dice()); PUT(0x32, dice()); PUT(0x33, dice()); }
	}
}
__attribute__((visibility("default"))) int po_phase = 20400;	/* polyorder.h */
static int told[CN_KINDS];
const char *chip_note_next(int *times) {	/* the next thing to be told, or 0: each kind the first time and whenever it has become ten times as often */
	int i; for (i = 0; i < CN_KINDS; i++) if (chip_notes[i] && chip_notes[i] >= told[i]) { told[i] = chip_notes[i] < 1 << 26 ? chip_notes[i] * 10 : 1 << 30; *times = chip_notes[i]; return chip_note_text[i]; } return 0;
}
void chip_note_reset(void) { memset(chip_notes, 0, sizeof chip_notes); memset(told, 0, sizeof told); }
static const struct { int mapper; uint8_t kind, build, feat; } T[] = { {753, 19, 5, 0x2F}, {716, 16, 2, 0x17}, {746, 46, 4, 0x17}, {740, 40, 1, 0x1F}, {734, 34, 2, 0x1F},  };
static readfunc r_[64]; static writefunc w_[64]; static uint8_t kind, build, feat, low, line, wait_, poly; static int16_t f[4]; static int at; static uint8_t st; static uint64_t since;	/* bit 0 of $5F10 as written, and when */
static void irq(void) { if (wait_) X6502_IRQBegin(FCEU_IQEXT2); else X6502_IRQEnd(FCEU_IQEXT2); }
/* near dot 337 of every line from the one before the picture on: the next line begins to be prepared.  The chip counts what the console reads, so its count begins again when drawing was off */
void (*chip_stop)(void);	/* the console stops drawing in the middle of a picture */
static void tick(int drawing) { if (!drawing) { if (at && chip_stop) chip_stop(); at = 0; if (wait_) { wait_ = 0; irq(); } return; } if (at == 240) { at = 0; wait_ = 0; irq(); return; } if (at && at == line && feat & 2) { wait_ = 1; irq(); } if (!at && st && scanline > 0 && scanline < 239) chip_note(CN_MIDDLE, 1); at++; }
static void tick0(int d) { if (d < 0) { at = 0; wait_ = 0; irq(); } else tick(d); }	/* -1: the picture is over */
static DECLFR(rd) {
	int a = A & 63; uint32_t v; switch (a) {
	case 0: return 'M'; case 1: return kind; case 2: return build; case 3: return feat; case 0x3D: return feat == 0x2F ? 8 : 0;	/* NX-FPS: 192 lines can be chosen */ case 0x3C: return feat & 2 ? wait_ << 7 : 0;
	case 0x2C: case 0x2D: case 0x2E: case 0x2F: if (!(feat & 1)) return 0; v = (uint32_t)((int32_t)f[0] * f[1]) - (uint32_t)((int32_t)f[2] * f[3]); return v >> 8 * (a & 3);
	case 0x26: if (kind == 16) return 0; if (poly) return r_[0x2E](0x5F2E); break;	/* things lost */
	case 0x20: case 0x21: if (poly || kind == 16) return 0; break;
	case 0x10: v = r_[a](A); if (scanline < 240 && PPU[1] & 0x18) return v;	/* the bit is taken over whenever no picture is being drawn, also when the screen is switched off */
		if (st && kind == 16 && timestampbase + timestamp - since < 30000) return v;	/* the dungeon chip waits for its first list */
		return (v & 0xFE) | st;
	case 6: case 7: case 0x0A: case 0x0B: case 0x0E: case 0x0F: case 0x24: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x38: case 0x39: case 0x3A: if (kind == 16) return 0; break;	/* counters that are left out */
	case 0x30: case 0x31: if (kind == 46) return r_[a - 4](0x5F00 + a - 4); break;	/* the scaler's counters made room for the result */
	} return r_[a](A);
}
static DECLFW(wr) {
	int a = A & 63; if ((a & 0x38) == 0x20) { if (feat & 1) { if (a & 1) f[a >> 1 & 3] = V << 8 | low; else low = V; } return; }
	if (poly && (a & 0x3E) == 0x28) { w_[a - 8](A - 8, V); return; }	/* place of the painted distance */
	if (a == 0x10) { if ((V & 1) != st) since = timestampbase + timestamp; st = V & 1; }
	if (a == 0x3C) { if (feat & 2) { line = V; wait_ = 0; irq(); } return; }
	w_[a](A, V);
}
static void watch(int a) { (void)a; }	/* only its presence counts: see m747.c */
void chip_common(void) {
	chip_note_reset();
	int i, a, n = -1; for (i = 0; i < (int)(sizeof T / sizeof *T); i++) if (T[i].mapper == iNESCart.mapper) n = i; if (iNESCart.mapper == 747) chance(47); if (n < 0 || !chip_final(&iNESCart)) return;
	chance(T[n].kind);
	kind = T[n].kind; build = T[n].build; feat = T[n].feat; poly = kind == 40 || kind == 34; low = line = wait_ = st = 0; since = 0; at = 0; chip_fill(f, sizeof f); chip_fill(&low, 1);
	KEEP("CFAC", f); KEEP("CLOW", low); KEEP("CLIN", line); KEEP("CWAI", wait_); KEEP("CAT ", at); KEEP("CST ", st); KEEP("CSIN", since);
	for (a = 0; a < 64; a++) { r_[a] = GetReadHandler(0x5F00 + a); w_[a] = GetWriteHandler(0x5F00 + a); } SetReadHandler(0x5F00, 0x5F3F, rd); SetWriteHandler(0x5F00, 0x5F3F, wr);
	if (feat & 2) { chip_line = tick0; if (!MapIRQHook) MapIRQHook = watch; }
}
