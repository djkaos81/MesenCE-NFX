/* GPL-2.0-or-later.  Mapper 747, NX-2D, for FCEUmm: the 2D chip is model/g2model.h, line by line.  Needs the hook m6_bg (milestone M6's patch).
   Made up is only the counter of bus faults (0).  For tests: g2_bad counts tiles whose place in the console's scroll (column, row) is not the one the chip counts */
#include "mapinc.h"
#include "chipstate.h"
#define m6_fault m747_fault
#ifndef TESTCORE
#define m6_snd_n m747_snd_n
#define m6_snd m747_snd
#endif
#include "g2model.h"
extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); int m6_fault, m6_snd_n; uint32_t m6_snd[LOGS];
g2 g2_chip; int g2_most, g2_turned, g2_bad, g2_log[1 << 16][6], g2_logn; static uint8_t prg_, win_, vis_, low_, id_, tab_, onr, obr, *wram; static uint16_t ix_; static uint64_t sh_; static uint16_t sum_, lsum_; uint16_t g2_sums[1 << 16]; static int ly = -1, col_, bad_, wlate_;
uint64_t g2_w[LOGS]; int g2_wn; uint64_t g2_l0[1 << 14]; int g2_l0n;      /* {cycle, register, value}; cycle at which each picture's line 0 begins */
static void banks(void) { setprg8r(0x10, 0x6000, win_); setprg16(0x8000, prg_); setprg16(0xC000, 31); setchr8(vis_); }
#define PP_VIS vis_
#define PP_LOW low_
#include "ppuport.h"
static int two_, fin_, tog_; static int pl_, pend_; static void irq(void) { if (pl_ | pend_) X6502_IRQBegin(FCEU_IQEXT); else X6502_IRQEnd(FCEU_IQEXT); }
static uint8_t il_, open_, we_, clo_; static int16_t cn_[4];            /* fin_: the final chip of phase IV: table 3, interrupt at a line, A * B - C * D, the save in bank 0 */
static uint8_t tp_, xa_, xb_;            /* two kinds of picture: $5F1C-$5F1E, taken over between two pictures */
static int inpic(void) { return (PPU[1] & 0x18) && scanline < 240 && ly >= 0; }
static int v_, v2_, vn_;
static void tile(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	g2 *c = &g2_chip; int y = scanline; if (y > 239) return;
	if (y != ly && !(y == 239 && ly < 0)) {                       /* the first tile fetched on a line is not always tile 0 */
		if (y == 0) { if (g2_l0n < 1 << 14) g2_l0[g2_l0n++] = timestampbase + timestamp; c->on = onr; c->objects = obr; sum_ = 0; { int ph = tp_ & 1 ? tog_ : tp_ >> 1; uint8_t v = ph ? xb_ : xa_; c->px = v & 15; c->mx = v >> 4 << 1; } if (c->on) { g2_begin(c); if (!vn_ || (v_ & 0x3FF) != (c->row0 << 5 | c->col0)) g2_bad += 34; } vn_ = 0; } ly = y;
		if (c->on) { g2_line(c, y); if (c->from && y >= c->from) g2_turned++; if (c->count > g2_most) g2_most = c->count; col_ = c->cut && y >= c->cut ? c->col2 : c->col0; sum_ = g2_sum(c, y, sum_); }
		if (y == 239) { if (c->on) { if (g2_bad != bad_) chip_note(CN_SCROLL, 1); if (c->late != wlate_ && c->late) chip_note(CN_SLOW, 1); if (c->dropped) chip_note(CN_PIECES, c->dropped); } bad_ = g2_bad; wlate_ = c->late; lsum_ = sum_; g2_sums[g2_logn & 65535] = sum_; if (g2_logn < 1 << 16) { int *l = g2_log[g2_logn++]; l[0] = c->most; l[1] = c->dropped; l[2] = c->late; l[3] = c->busiest; l[4] = g2_bad; l[5] = c->id; } ly = -1; g2_swap(c); tog_ ^= 1; }       /* the emulator does not fetch tile 33 of every line, so the picture ends here */
	}
	if (c->on && x < 34) { *at = c->strip[x][0]; *p0 = c->strip[x][1]; *p1 = c->strip[x][2]; if (c->cut && (y == c->cut || y == c->cut - 1)) return; /* black lines */ if (x < 33 && ((cell & 31) != ((col_ + x) & 31) || (cell >> 5 & 31) != (c->row0 + 1 + ((c->f0 + y) >> 3)) % 30)) g2_bad++; (void)fine; }
}
#ifndef CC_SHIM
static writefunc w6_; static DECLFW(ww6) { v2_ = (v2_ << 8 | V) & 0x3FFF; v_ = v2_; vn_ = 1; w6_(A, V); }	/* the last place written to $2006 between two pictures: the chip reads the map row above line 0 with it */
#endif
static DECLFR(rd) { g2 *c = &g2_chip; switch (A & 63) { case 0: return 'M'; case 1: return two_ && !fin_ ? 48 : 47; case 2: return fin_ ? 4 + fin_ : 1; case 3: return fin_ > 1 ? 0x27 : fin_ ? 0x17 : 2; case 0x3C: return fin_ ? pl_ << 7 | pend_ << 6 : 0; case 0x3D: return fin_ > 1 ? 0x17 : fin_ ? 7 : 0; case 0x10: return c->ready << 7 | c->on; case 0x22: return c->id; case 0x23: return c->late; case 0x24: return c->most; case 0x26: return c->dropped; case 0x28: return lsum_; case 0x29: return lsum_ >> 8; case 0x2A: return 240; case 0x2C: case 0x2D: case 0x2E: case 0x2F: if (fin_) return (uint32_t)(cn_[0] * cn_[1] - (uint32_t)(cn_[2] * cn_[3])) >> 8 * (A & 3); } return 0; }
static DECLFW(wr) { g2 *c = &g2_chip; if (g2_wn < LOGS) g2_w[g2_wn++] = (uint64_t)(timestampbase + timestamp) << 16 | (A & 63) << 8 | V; switch (A & 63) {
	case 0x10: onr = V & 1; obr = V >> 1 & 1; if (!inpic()) c->on = onr; c->objects = obr; break; case 0x12: tab_ = V & (fin_ > 1 ? 15 : 3); break; case 0x13: ix_ = (ix_ & 0x700) | V; break; case 0x14: ix_ = (ix_ & 255) | (V & 7) << 8; break;
	case 0x15: sh_ = sh_ >> 8 | (uint64_t)V << 32; break;
	case 0x16: sh_ = sh_ >> 8 | (uint64_t)V << 32; if ((tab_ & 3) == 0) c->list[c->shown ^ !(tab_ & 4)][ix_ & 511] = sh_ >> 24; if ((tab_ & 3) == 1) c->tab[ix_ & 127] = sh_ & 0xFFFFFFFFFULL; if ((tab_ & 3) == 2) c->res[ix_] = sh_ >> 24; if (fin_ && (tab_ & 3) == 3) { int a = ix_ & 511; c->own[a < 256 ? a : 256 | (a & 127)] = V; } ix_ = (ix_ + (tab_ & 8 && ix_ & 1 ? 3 : 1)) & 2047; break;
	case 0x17: c->ready = 1; if (!inpic()) g2_swap(c); break; case 0x18: c->late = 0; break; case 0x1B: pend_ = 0; irq(); break; case 0x3C: if (fin_) { il_ = V; pl_ = 0; irq(); } break; case 0x1C: if (two_) tp_ = V & 3; break; case 0x1D: if (two_) xa_ = V; break; case 0x1E: if (two_) xb_ = V; break;
	case 0x19: prg_ = V & 31; banks(); break; case 0x38: vis_ = V & 63; banks(); break; case 0x39: low_ = V; banks(); break; case 0x3A: if (fin_) { win_ = V & 7; open_ = V >> 4 == 10; we_ = (V & 15) != 0; } else { win_ = V >> 3 == 20 ? V & 7 : 0; open_ = we_ = win_ != 0; } banks(); break; }
	if (fin_ && (A & 0x38) == 0x20) { if (A & 1) cn_[A >> 1 & 3] = V << 8 | clo_; else clo_ = V; } }
static DECLFR(rw_) { return open_ ? CartBR(A) : X.DB; }
static DECLFW(ww_) { if (open_ && we_) CartBW(A, V); }
static DECLFW(snd) { if (m6_snd_n < LOGS) m6_snd[m6_snd_n++] = (A & 511) << 8 | V; }
static void restore(int v) { (void)v; g2_chip.chr = CHRptr[0]; g2_chip.lead = fin_ > 1 ? g2_chip.list[g2_chip.shown][508] >> 12 : 0; banks(); PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEP("PRG ", prg_); KEEP("WBNK", win_); KEEP("VIS ", vis_); KEEP("LOW ", low_); KEEP("ID  ", id_); KEEP("TAB ", tab_); KEEP("ONR ", onr); KEEP("OBR ", obr); KEEP("IX  ", ix_); KEEP("SH  ", sh_); KEEP("SUM ", sum_); KEEP("LSUM", lsum_); KEEP("LY  ", ly); KEEP("COL ", col_); KEEP("PLC6", v2_); KEEP("PLCV", v_); KEEP("PLCN", vn_);
	KEEP("WOPN", open_); KEEP("WWRI", we_); KEEP("ILIN", il_); KEEP("ILWT", pl_); KEEP("SPWT", pend_); KEEP("CALC", cn_); KEEP("CLOW", clo_);
	KEEP("TWOP", tp_); KEEP("TWOA", xa_); KEEP("TWOB", xb_); KEEP("TWOT", tog_); KEEPRAM("WRAM", wram, 65536); KEEPFROM("CHIP", g2_chip, list); KEEPCHR(); GameStateRestore = restore;
}
/* the interrupts come when the first two tiles of a line are read, near dot 337 of the line before; FCEUmm draws a line only at its end, so the place where tiles are made would be about 90 cycles late */
static int nth; extern void (*chip_line)(int drawing);
static void tick(int d) { g2 *c = &g2_chip; if (d <= 0) { nth = 0; pl_ = pend_ = 0; irq(); return; } if (nth && nth < 240) { if (nth == il_) pl_ = 1; if (c->on && c->cut && nth == c->cut - 1) pend_ = 1; irq(); } nth++; }
static void watch(int a) { (void)a; }	/* only its presence counts: with it FCEUmm no longer lets the processor run up to 117 cycles ahead of the picture, which made an interrupt at a line come up to one line late */
static void power(void) {
#ifndef CC_SHIM
	if (GetWriteHandler(0x2006) != ww6) { w6_ = GetWriteHandler(0x2006); SetWriteHandler(0x2006, 0x2006, ww6); }
#endif
	vn_ = 0; keep_(); MapIRQHook = watch; chip_line = tick; nth = 0; memset(cn_, 0, sizeof cn_); clo_ = tab_ = id_ = 0; ix_ = 0; sh_ = 0;
	prg_ = win_ = vis_ = low_ = onr = obr = 0; il_ = open_ = we_ = pl_ = pend_ = 0; ly = -1; g2_chip.final = 0; g2_bad = bad_ = wlate_ = g2_logn = g2_wn = g2_l0n = 0; g2_reset(&g2_chip, CHRptr[0]); g2_chip.final = fin_; banks(); m6_bg = tile;
	SetReadHandler(0x8000, 0xFFFF, CartBR); SetReadHandler(0x6000, 0x7FFF, rw_); SetWriteHandler(0x6000, 0x7FFF, ww_); SetReadHandler(0x5F00, 0x5F3F, rd); SetWriteHandler(0x5F00, 0x5F3F, wr); SetWriteHandler(0x5400, 0x55FF, snd); pp_install();
}
static void init(CartInfo *info) { two_ = fin_ = 0; tp_ = xa_ = xb_ = tog_ = 0; info->Power = power; wram = (uint8_t *)FCEU_gmalloc(65536); SetupCartPRGMapping(0x10, wram, 65536, 1); memset(wram, 0xFF, chip_saves(info, wram)); two_ = 1; fin_ = 2; }
void Mapper747_Init(CartInfo *info) { init(info); }
