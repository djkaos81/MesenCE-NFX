/* GPL-2.0-or-later.  Mapper 753, NX-FPS, for FCEUmm: the engine is interface/sector.c, line by line, with memory and tables as they are at that moment.
   Made up are only the counters of the real circuit: bus faults, clocks of the slowest line.  Needs the hooks m6_bg and m9_spr of milestone M9's patch. */
#include "mapinc.h"
#include "sector.h"
#include "chipstate.h"
#include <stdio.h>
#include <stdlib.h>
#define getenv(x) ((char *)0)	/* the switches for tests are off in the player */
extern int m6_fault, m6_snd_n; extern uint32_t m6_snd[LOGS]; extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); extern int (*m9_spr)(int nth, uint8_t *p0, uint8_t *p1); extern uint8_t m9_bank;
static uint8_t prg_, win_, vis_, low_, *wram; static int rest, zero; uint8_t *m15_ram, *m15_chr; int m15_sprbad, m15_late, m15_log_n, m15_frames; uint32_t m15_log[1 << 16]; uint16_t m15_sums[1 << 16];     /* tests: sprites that do not fit the named columns; cycles at every $5FF0 + n write; checksum of every picture */
/* tests/rom.sh: with M15_TRACE=file every write to the chip, the start of every picture, the sprites of every line and every checksum, for the simulated chip */
static FILE *trace; static int pno = -1; static FILE *dump; static void note(int kind, uint32_t a, uint32_t b) { uint32_t q[4] = {kind, (uint32_t)(timestampbase + timestamp), a, b}; if (trace) fwrite(q, 4, 4, trace); }
static void banks(void) { m9_bank = prg_; if (win_) setprg8r(0x10, 0x6000, win_ & 7); setprg16(0x8000, prg_); setprg16(0xC000, 7); setchr8(vis_); }
#define PP_VIS vis_
#define PP_LOW low_
#include "ppuport.h"
static void last(void) { sector_begin(); zero = 1; }
static void end(void) { sector_end(); if (sector_read(0x10) & 1) { if (sector.late) chip_note(CN_SLOW, sector.late); if (sector.deep > 22) chip_note(CN_DEEP, 1); if (sector.lost) chip_note(CN_ROOM, 1); } note('E', sector.sum, (sector_read(0x10) & 1) | sector.seen << 8); if (!(sector_read(0x10) & 1)) { sector_begin(); zero = 1; } m15_sums[m15_frames++ & 0xFFFF] = sector.sum; rest = 1; }
static void idle(int c) { if (rest) { rest += c; if (rest > 1611) { rest = 0; zero = 0; sector_line(0); } } }        /* line 0 is drawn 900 us after the last read */
static int spr15(int nth, uint8_t *p0, uint8_t *p1) {
	int y = scanline + 1; if (!(sector_read(0x10) & 1) || y < 1 || y >= sector_height()) return 0;
	if (nth < 0) { int n = ~nth; if (n) note('S', y, n); if (n != sector.sprn[y]) m15_sprbad++; while (sector.sprn[y] < n && sector.sprn[y] < 8) { int k = sector.sprn[y]++; sector.spr[y][k][0] = sector.spr[y][k][1] = 0; } sector.sprn[y] = n > 8 ? 8 : n; return 0; }
	if (nth >= sector.sprn[y]) *p0 = *p1 = 0; else { *p0 = sector.spr[y][nth][0]; *p1 = sector.spr[y][nth][1]; } return 1;
}
static int before;
static void tile15(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	int y = scanline > 239 ? 0 : scanline;
	if (y != before) { if (y == 0) { note('P', 0, 0); pno++; if (dump) fclose(dump), dump = 0; if (getenv("M15_DUMP") && atoi(getenv("M15_DUMP")) == pno) dump = fopen(getenv("M15_DUMPTO") ? getenv("M15_DUMPTO") : "/tmp/dump.emu", "wb"); } before = y; sector_line(y + 1); } 
	if (x == 31 && y == 239) end();
	if (sector_read(0x10) & 1 && y < sector_height()) { *at = *p0 = *p1 = 0; if (dump && x >= 0 && x < 32) fwrite(sector.cell[y][x], 1, 3, dump); if (x >= 0 && x < 32) { const uint8_t *w = sector.cell[y][x]; *at = w[0]; *p0 = w[1]; *p1 = w[2]; } }
	if (x == 31 && y == sector_height() - 1) last();
}
static DECLFR(rd15) {
	switch (A & 63) { case 0x25: return m6_fault == 5; case 0x26: return sector.slowest & 255; case 0x27: return sector.slowest >> 8; case 0x28: return (sector_read(0x28)) ^ (m6_fault == 2); case 0x2A: return m6_fault == 4 ? 239 : sector_read(0x2A); }
	return sector_read(A);
}
static DECLFW(wr15) {
	note('W', A & 63, V);
	switch (A & 63) {
	case 0x19: prg_ = V & 31; banks(); return; case 0x38: vis_ = V & 63; banks(); return; case 0x3A: win_ = chip_window(V); banks(); return;
	case 0x39: low_ = V; banks(); return;
	}
	sector_write(A, V);
}
static DECLFW(snd15) { if (m6_snd_n < LOGS) m6_snd[m6_snd_n++] = (uint32_t)(m15_frames & 0x7FFF) << 17 | (A & 511) << 8 | V; }
static DECLFW(mark15) { m15_log[m15_log_n++ & 0xFFFF] = (uint32_t)(A & 15) << 28 | ((uint32_t)(timestampbase + timestamp) & 0xFFFFFFF); }
static DECLFR(rdw15) { return win_ ? CartBR(A) : X.DB; }
static DECLFW(wrw15) { if (win_ && win_ != 8) CartBW(A, V); }
/* $2006/$2007 while the screen is off: the program's own bank */
static uint16_t va; static uint8_t vt; static readfunc old2; static writefunc old1, old6, old7;
static DECLFW(w2001) { old1(A, V); banks(); }
static DECLFW(w2006) { if (!vt) va = (va & 0xFF) | (V & 63) << 8; else va = (va & 0xFF00) | V; vt ^= 1; old6(A, V); }
static DECLFR(r2002) { vt = 0; return old2(A); }
static DECLFW(w2007) { old7(A, V); va += PPU[0] & 4 ? 32 : 1; va &= 0x3FFF; }
static void restore(int v) { (void)v; banks(); PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEP("PRG ", prg_); KEEP("WBNK", win_); KEEP("VIS ", vis_); KEEP("LOW ", low_); KEEP("REST", rest); KEEP("ZERO", zero); KEEP("LAST", before); KEEP("VA  ", va); KEEP("VT  ", vt); KEEP("FRMS", m15_frames); KEEPRAM("WRAM", wram, 65536); sector_keep(); KEEPCHR(); GameStateRestore = restore;
}
static void power15(void) {
	keep_(); before = 0; va = vt = 0;
	if (trace) fclose(trace); trace = getenv("M15_TRACE") ? fopen(getenv("M15_TRACE"), "wb") : 0; prg_ = win_ = vis_ = low_ = 0; rest = zero = 0; m15_sprbad = m15_log_n = m15_frames = m6_snd_n = 0; m15_chr = CHRptr[0]; sector_reset(CHRptr[0], 524288); banks(); m9_spr = spr15; m6_bg = tile15; MapIRQHook = idle;
	SetReadHandler(0x8000, 0xFFFF, CartBR); SetReadHandler(0x6000, 0x7FFF, rdw15); SetWriteHandler(0x6000, 0x7FFF, wrw15); SetReadHandler(0x5F00, 0x5F3F, rd15); SetWriteHandler(0x5F00, 0x5F3F, wr15); SetWriteHandler(0x5400, 0x55FF, snd15); SetWriteHandler(0x5FF0, 0x5FFF, mark15);
	old2 = GetReadHandler(0x2002); old1 = GetWriteHandler(0x2001); SetWriteHandler(0x2001, 0x2001, w2001); pp_install(); old6 = GetWriteHandler(0x2006); old7 = GetWriteHandler(0x2007); SetReadHandler(0x2002, 0x2002, r2002); SetWriteHandler(0x2006, 0x2006, w2006); SetWriteHandler(0x2007, 0x2007, w2007);
}
static void init15(CartInfo *info) { sector_short = 0; info->Power = power15; wram = m15_ram = (uint8_t *)FCEU_gmalloc(65536); SetupCartPRGMapping(0x10, wram, 65536, 1); memset(wram, 0xFF, chip_saves(info, wram)); }
void Mapper753_Init(CartInfo *info) { sector_kind = 19; sector_seen = sector_lines = 1; init15(info); sector_short = 1; }
