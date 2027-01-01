/* GPL-2.0-or-later.  Mapper 746 (hdl/mapper_r1.v) for FCEUmm: scaled objects, road, panorama = model/r1chip.h with model/road_real.h, line by line.  Needs the hook m6_bg (milestone M6's patch).  Made from G1's m747.c
   Made up is only the counter of bus faults (0).  For tests: r1_bad counts tiles shown while the console's fine scroll is not the one the chip was told (whole address: row, column and line); r1_log for each picture {objects, parts, most reads, refused, missed, late, fullest line}, r1_sums its checksum */
#include "mapinc.h"
#include "chipstate.h"
#define m6_fault m746_fault
#ifndef TESTCORE
#define m6_snd_n m746_snd_n
#define m6_snd m746_snd
#endif
#include "road_real.h"
#include "r1chip.h"
extern uint8_t XOffset; extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); int m6_fault, m6_snd_n; uint32_t m6_snd[LOGS];
r1c r1_chip; r1_mem r1_table4; int r1_bad, r1_log[1 << 16][7], r1_logn, r1_early; uint16_t r1_sums[1 << 16]; static int on, onr, obr, nrr, lines_, busy_; static uint64_t until_; static uint8_t prg_, win_, vis_, low_, id_, late_, tab_, *wram; static uint16_t ix_; static uint64_t sh_; static uint16_t sum_, lsum_; static int most_, ref_, miss_, full_, bad_; static int ly = -1;
#define NOW (timestampbase + timestamp)
static void banks(void) { setprg8r(0x10, 0x6000, win_ & 7); setprg16(0x8000, prg_); setprg16(0xC000, 31); setchr8(vis_); }
#define PP_VIS vis_
#define PP_LOW low_
#include "ppuport.h"
static void fin(void) {      /* line 239 is over: the lists are taken now and worked on for about 1,100 to 1,650 cycles */
	int i; r1c *c = &r1_chip; most_ = ref_ = miss_ = full_ = 0; for (i = 0; i < 240; i++) { if (c->e.c_reads[i] > most_) most_ = c->e.c_reads[i]; if (c->e.c_clk[i] > full_) full_ = c->e.c_clk[i]; } if (c->e.late) chip_note(CN_SLOW, c->e.late); if (c->e.refused || c->e.missed) chip_note(CN_PIECES, c->e.refused + c->e.missed); if (r1_bad != bad_) chip_note(CN_SCROLL, 1); bad_ = r1_bad; ref_ = c->e.refused; miss_ = c->e.missed; if (c->e.late) late_++; id_++;
	if (r1_logn < 1 << 16) { int *l = r1_log[r1_logn++]; l[0] = c->shown; l[1] = c->e.np; l[2] = most_; l[3] = ref_; l[4] = miss_; l[5] = c->e.late; l[6] = full_; }
	if (busy_ == 1) { c->ready = 1; r1c_picture(c); busy_ = 2; until_ = NOW + 1100 + 6 * c->shown; } }
static int waits(void) { if (busy_ == 2 && NOW >= until_) busy_ = 0; return busy_ != 0; }
static int fxs, fys, rows_;      /* rows_ = the row that line shows; the console's own address must name it too, because its lowest ten bits read the picture memory */
static void tile(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	r1c *c = &r1_chip; int y = scanline; if (y > 239) return;
	if (y != ly && !(y == 239 && ly < 0)) {                       /* the first tile fetched on a line is not always tile 0 */
		if (y == 0) { on = onr; c->objects = obr; c->noroad = nrr; sum_ = 0; if (on) r1c_begin(c); fxs = c->fx; fys = c->f0; } ly = y;
		if (on) { rows_ = c->row; r1c_line(c, y); if (!lines_ || y < lines_) sum_ = r1c_sum(c, y, sum_); }
		if (y == 239) { lsum_ = sum_; ly = -1; if (on) { r1_sums[r1_logn & 65535] = sum_; fin(); } }       /* the emulator does not fetch tile 33 of every line, so the picture ends here */
	}
	if (on && x < 34 && (!lines_ || y < lines_)) { *at = c->strip[x][0]; *p0 = c->strip[x][1]; *p1 = c->strip[x][2]; if (XOffset != fxs || fine != ((y + fys) & 7) || cell != (rows_ << 5 | ((c->col0 + x) & 31))) r1_bad++; }
}
static DECLFR(rd) { r1c *c = &r1_chip; switch (A & 63) { case 0: return 'M'; case 1: return 46; case 2: return 1; case 3: return 2; case 0x10: return waits() << 7 | on; case 0x22: return id_; case 0x23: return late_; case 0x24: return most_; case 0x26: return ref_ > 255 ? 255 : ref_; case 0x27: return miss_ > 255 ? 255 : miss_; case 0x28: return lsum_; case 0x29: return lsum_ >> 8; case 0x2A: return 240; case 0x2B: return c->e.np; case 0x2C: return full_ >> 4; } return 0; }
static DECLFW(wr) { r1c *c = &r1_chip; switch (A & 63) {
	case 0x10: onr = V & 1; obr = V >> 1 & 1; nrr = V >> 2 & 1; c->objects = obr; c->noroad = nrr; break; case 0x11: lines_ = V & 0xF8; if (lines_ >= 240) lines_ = 0; break; case 0x12: tab_ = V & 7; break; case 0x13: ix_ = (ix_ & 0x700) | V; break; case 0x14: ix_ = (ix_ & 255) | (V & 7) << 8; break;
	case 0x15: sh_ = sh_ >> 8 | (uint64_t)V << 32; break;
	case 0x16: sh_ = sh_ >> 8 | (uint64_t)V << 32; if (waits() && (tab_ == 0 || tab_ == 5 || (tab_ == 4 && ix_ < 64))) { r1_early++; chip_note(CN_EARLY, 1); }                    /* written while the chip still needs the old lists */
		if (tab_ == 0) c->obj[ix_ & 127] = sh_ & 0xFFFFFFFFFULL; if (tab_ == 1) c->e.tab[ix_ & 127] = sh_ & 0xFFFFFFFFFULL; if (tab_ == 2) c->e.ins[ix_ & 1023] = sh_ >> 24; if (tab_ == 3) c->e.rec[ix_ & 511] = sh_ & 0xFFFFFFFFFULL; if (tab_ == 4) r1_table4.w[ix_ & 64 ? ix_ & 127 : ix_ & 7] = sh_ >> 8; if (tab_ == 5) c->num[ix_ & 7] = sh_ >> 24; ix_ = (ix_ + 1) & 2047; break;
	case 0x17: if (busy_ != 1) busy_ = 1; break; case 0x18: late_ = 0; break;
	case 0x19: prg_ = V & 31; banks(); break; case 0x38: vis_ = V & 63; banks(); break; case 0x39: low_ = V; banks(); break; case 0x3A: win_ = chip_window(V); banks(); break; } }
static DECLFR(rw_) { return win_ ? CartBR(A) : X.DB; }
static DECLFW(ww_) { if (win_ && win_ != 8) CartBW(A, V); }
static DECLFW(snd) { if (m6_snd_n < LOGS) m6_snd[m6_snd_n++] = (A & 511) << 8 | V; }
static void restore(int v) { (void)v; r1_chip.e.chr = CHRptr[0]; r1_chip.user = &r1_table4; r1_table4.r.c = r1_table4.c; banks(); PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEP("ON  ", on); KEEP("ONR ", onr); KEEP("OBR ", obr); KEEP("NRR ", nrr); KEEP("VLIN", lines_); KEEP("BUSY", busy_); KEEP("UNTL", until_); KEEP("PRG ", prg_); KEEP("WBNK", win_); KEEP("VIS ", vis_); KEEP("LOW ", low_); KEEP("ID  ", id_); KEEP("LATE", late_); KEEP("TAB ", tab_); KEEP("IX  ", ix_); KEEP("SH  ", sh_); KEEP("SUM ", sum_); KEEP("LSUM", lsum_);
	KEEP("MOST", most_); KEEP("REF ", ref_); KEEP("MISS", miss_); KEEP("FULL", full_); KEEP("LY  ", ly); KEEP("FXS ", fxs); KEEP("FYS ", fys); KEEP("ROWS", rows_); KEEPRAM("WRAM", wram, 65536);
	KEEPFROM("OBJP", r1_chip.e, ins); KEEPFROM("CHIP", r1_chip, obj); KEEPTO("TAB4", r1_table4, r); KEEPFROM("ROAD", r1_table4.r, nc); KEEP("RCAM", r1_table4.cam); KEEPCHR(); GameStateRestore = restore;
}
static void power(void) {
	keep_(); prg_ = win_ = vis_ = low_ = on = onr = obr = nrr = lines_ = busy_ = late_ = id_ = 0; ly = -1; r1_bad = bad_ = r1_logn = r1_early = 0; memset(&r1_chip, 0, sizeof r1_chip); memset(&r1_table4, 0, sizeof r1_table4); r1_chip.e.chr = CHRptr[0]; r1_chip.user = &r1_table4; banks(); m6_bg = tile;
	SetReadHandler(0x8000, 0xFFFF, CartBR); SetReadHandler(0x6000, 0x7FFF, rw_); SetWriteHandler(0x6000, 0x7FFF, ww_); SetReadHandler(0x5F00, 0x5F3F, rd); SetWriteHandler(0x5F00, 0x5F3F, wr); SetWriteHandler(0x5400, 0x55FF, snd); pp_install();
}
void Mapper746_Init(CartInfo *info) { info->Power = power; wram = (uint8_t *)FCEU_gmalloc(65536); SetupCartPRGMapping(0x10, wram, 65536, 1); memset(wram, 0xFF, chip_saves(info, wram)); }
