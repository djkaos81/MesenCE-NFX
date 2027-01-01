/* Mapper 734 (hdl/mapper_m13.v with M13_ORDER, M13_FAR and M14_STRIP; M14): 732 with one mask bit for every polygon, order from the farthest corner, strips of road and a window to
   the work memory. walkunit.h makes the pictures with whole numbers as the design does. When the unit is done and what the line engine leaves out is worked out clock by clock (polyorder.h, polystore.h). The registers of the lean build with M13_SUM. GPL-2.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
#define FARORDER
#define out m14_out
#define mask m14_mask_now
#include "m14unit.h"
extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1);
void Mapper700_Init(CartInfo *info); void m6_rd_wr_power(readfunc *r, writefunc *w);
static readfunc rd0; static writefunc wr0; static utab T; uint8_t m14_out[240 * 96]; static uint8_t onr, on, id, drawn, nd, nr, busy, viol, wb, b_[4]; static uint16_t tp, xa, sumv; uint16_t m14_mask_now[256]; static int32_t t44, t45; static int lost, seen_work;
uint32_t m14_pair[64]; int m14_sum;
static int lc_n = -1, lc_form, lc_blank = 1, lc_end;       /* polygons of the picture to come, -1: none; see add_livecolours.py */
static void lc_last(void) { int i; uint16_t s = 0; for (i = 0; i < 240 * 96; i++) s = (uint16_t)((s << 1 | s >> 15) + out[i]); sumv = s; m14_sum = s; lc_end = 1; }
uint8_t m14_ram[8][8192];
#define ram m14_ram
int32_t m14_run[256], m14_used[256]; uint16_t m14_mask[256]; int m14_info[4]; int m14_prof_n = 0; int64_t m14_prof[LOGS]; int m14_snd_n = 0; uint32_t m14_snd[LOGS]; static uint32_t frame_n;
/* the chip's own steps, words 240 to 255 of the run memory: see add_steps.py */
static int steps_lost; static const int32_t steps_[16] = {0x3d2fb,0x3,0x212db,0x27f11,0x3c058,0x3,0x3c459,0xb,0x2c85a,0x27e4b,0x3f258,0x3,0x3f659,0xb,0x33a5a,0xfe4b};
static void steps_write(int xa, int32_t v) { if (xa < 256 ? xa > 63 : xa < 512 && xa > 256 + 239 && (v & 0x3FFFF) != steps_[xa & 15]) steps_lost = 1; }
/* the painted distance: 512 dots round, two paintings: $5F20 {01 = rows 0 to 15, 10 = rows 16 to 31, 00, page, fine x 3}, $5F21 fine line; shade 448 + 4 x (row & 15) + value wherever no polygon lies (shade 0) */
extern uint32_t m6_addr; static uint8_t pano, pa_set, pa_fy; static int pa_c0; int m14_pabad;
static void paint(int y, int x, int cell, int fine) {
	uint16_t *s = u_sh[y] + 8 * x; int i, row = cell >> 5 & 31, f = pa_set & 7, left; if (!x) pa_c0 = cell & 31; if (m6_addr & 0x800 || !(pa_set & (row & 16 ? 128 : 64))) return;
	if (((y + pa_fy) & 7) != fine) m14_pabad++; left = (pa_set >> 3 & 1) * 256 + pa_c0 * 8 + f - 16;
	for (i = 0; i < 8; i++) if (!s[i]) {
		int q = 8 * x + i, d, k, l = row << 3 | fine; const uint8_t *m;	/* 33 columns are needed, 32 can be named: a few dots at one edge come from the other, */
		if (f < 4 && q > 255 - f) { q -= 256; l = l == 239 ? 0 : (l + 1) & 255; } else if (f >= 4 && q < 8 - f) { q += 256; l = l ? l - 1 : 239; }	/* and from the line after or before */
		d = (left + q) & 511; m = CHRptr[0] + (480 << 10 | (d >> 8) << 14 | (l & 7) << 11 | (l >> 3) << 5 | (d >> 3 & 31)); k = 7 - (d & 7); s[i] = 448 + 4 * (row & 15) + (m[0] >> k & 1) + 2 * (m[1024] >> k & 1);
	}
}
static urec pend[512 * 9];	/* the polygons for the picture to come */ static uint8_t prg_;
#define FETCH(first, i, p) u_fetch(CHRptr[0] + (((first) + ((i) >> 3) & 2047) >> 3) * 2048, ((first) + ((i) >> 3) & 7) * 8 + ((i) & 7), p)	/* group of eight polygons, 11 bits */
#include "polyorder.h"
static po_store store_;	/* the places of the picture that is shown, and what came of the next one */
#define PS_BOARD
#include "polystore.h"
int m14_limit = 255;	/* records a picture: 255 with one store of 384 places for two pictures: NX-3D */
#define SHARED (m14_limit > 192)	/* one store of 384 places for two pictures, else 192 for each */
static int final_, late_; static uint8_t drop_[256]; static int16_t blank_[240];
static int works(void) { return final_ ? on && ck_now() < store_.done : on && scanline >= 0 && scanline < busy; }
/* the chip's own order and time.  What has no place when the picture is over is missing */
static int in_order(urec *r) {
	static uint32_t id[4096]; int c = po_order(1, m14_run, mask, nr, T.r[12], T.r[13], CHRptr[0], pano ? pa_fy : 0, &store_, id, 4096), j, a = -1, n = 0, k, cuts, most = store_.n;
	for (j = 0; j < c && n < most; j++) {
		const int32_t *R; upoly p; if (a != (int)(id[j] >> 16)) { a = id[j] >> 16; u_mix(m14_run + 16 * a, m14_run + 224, T.r); } R = m14_run + 16 * a; FETCH(R[12], id[j] & 65535, &p);
		p.base = (p.base + R[14]) & 511; k = (R[14] >> 9) & 511; p.prio = ((p.prio ^ k) & 256) | ((p.prio + k) & 255); k = u_transform(&T, &p, r + n, &cuts); if (k > 0) n += k;
	}
	return n < most ? n : most;
}
/* shown = records of the picture that the console draws meanwhile */
int m14_phase, m14_place, m14_late, m14_over;	/* m14_place = line at which the last polygon got its place, 240 = not all did */
static void places_free(int shown) { int i; po_odd = (id ^ m14_phase) & 1; ck_.nlate = ps_lines(pend, store_.place, shown, store_.fre, SHARED ? 384 : shown, 0, drop_, blank_, ck_.late); ck_.tl = ck_.to = ck_.nover = 0; for (m14_over = i = 0; i < shown; i++) m14_over += drop_[i] && pend[i].y[0] < 959; m14_late = ck_.nlate; store_.open = !SHARED; store_.nw = 0; store_.limit = m14_limit; store_.n = store_.sent = 0; store_.last = store_.done = 0; store_.ok = -PO_NEVER; if (SHARED && store_.fre[store_.wa] > 0) po_seek(&store_, -30000, PO_END); }
static void places_after(void) {	/* what is left of the shown picture goes when the next one begins; the search for a place goes on */
	static uint8_t own[384]; int i; if (!SHARED || store_.ok <= PO_END) return; memset(own, 0, sizeof own); for (i = 0; i < store_.n; i++) own[store_.place[i]] = 1;
	for (i = 0; i < 384; i++) if (!own[i]) store_.fre[i] = PO_END + 4 + 2 * i; po_seek(&store_, PO_END + 1, PO_NEVER);
}
static void put_word(int xa, int32_t v) { if (xa & 256) { if (v & 0x20000) v -= 0x40000; m14_run[xa & 255] = v; } else { if (v & 0x20000) v -= 0x40000; if (xa == 44) T.r[12] = v; if (xa == 45) T.r[13] = v; } }
/* the console has stopped drawing before the picture was over: what was not ready is missing in the next one */
static void stopped(void) {
	int64_t now = ck_now(); int n = 0; ck_count(&lost, &late_, now); ck_.tl = ck_.nlate; ck_.to = ck_.nover; if (!on || now > PO_END || !(ck_.miss || now < store_.done)) { ck_.miss = 0; return; }
	ck_.miss = 0; if (lost < 255) lost++; chip_note(CN_STOP, 1); while (n < lc_n && store_.when[n] <= now) n++; if (n < store_.n) { if (SHARED && n) store_.wa = (store_.place[n - 1] + 1) % 384; store_.n = n; for (int i = 0; i < 384; i++) if (store_.fre[i] > now) store_.fre[i] = PO_NEVER; store_.ok = PO_NEVER; places_after(); } if (lc_n > n) lc_n = nd = n; store_.done = now;
}
static void frame(void) {
	urec *r = pend; int a, i, k, n = 0, cuts, all = 0; uint16_t s = 0; ck_count(&lost, &late_, PO_NEVER); if (ck_.pend) { ck_.pend = 0; put_word(ck_.xa, ck_.v); } ck_.since = timestampbase + timestamp; on = onr; places_free(lc_n < 0 ? 0 : lc_n); store_.done = -PO_NEVER; if (lc_n >= 0) { int now = T.form; T.form = lc_form; u_drop = final_ ? drop_ : 0; u_blank = final_ ? blank_ : 0; u_draw(&T, r, lc_n); T.form = now; if (m14_over) chip_note(CN_LINE, m14_over); if (m14_late) chip_note(CN_LATE, m14_late); } lc_blank = lc_n < 0; lc_end = 0; lc_n = -1; memcpy(m14_pair, T.pair, sizeof m14_pair); id++; frame_n++; drawn = nd; nd = 0; busy = 0; memcpy(m14_used, m14_run, sizeof m14_run); memcpy(m14_mask, mask, sizeof mask);
	if (!on) { return; }
	 T.form = 3;
	for (a = 0; a < (steps_lost ? 0 : nr); a++) {
		const int32_t *R = m14_run + 16 * a; int set = R[13] >> 12 & 63; u_mix(R, m14_run + 224, T.r);
		if ((R[13] & 1023) > 504) chip_note(CN_LIST, 1); for (i = 0; i < (R[13] & 1023) && i < 512; i++) { upoly p; if (set & 32 && !(mask[((set & 7) << 5 | i >> 4) & 255] >> (i & 15) & 1)) continue; FETCH(R[12], i, &p); all++; p.base = (p.base + R[14]) & 511; k = (R[14] >> 9) & 511; p.prio = ((p.prio ^ k) & 256) | ((p.prio + k) & 255); k = u_transform(&T, &p, r + n, &cuts); if (k > 0) n += k; else if (k < 0) chip_note(CN_CORNERS, 1); if (n > 511 * 9 - 9) n = 511 * 9 - 9; }
	}
	m14_info[0] = all; m14_info[1] = n; busy = 20 + all * 9 / 20 > 239 ? 239 : 20 + all * 9 / 20; m14_info[2] = busy; if (steps_lost) { store_.all = 1; store_.done = 0; } else n = in_order(pend); places_after(); ck_.miss = !store_.all; if (!store_.all) store_.done = PO_END; ck_.nover = store_.sent > m14_limit ? store_.sent - m14_limit < 256 ? store_.sent - m14_limit : 256 : 0;
	if (final_ || SHARED) { busy = (int)((store_.done > 0 ? store_.done : 0) / 3175); if (busy > 240) busy = 240; m14_info[2] = busy; } m14_place = store_.all ? (int)(store_.last / 3175) : 240; if (ck_.miss) chip_note(CN_LOAD, 1); else if (SHARED && m14_place > 200) chip_note(CN_NEAR, 1); if (ck_.nover) chip_note(CN_RECORDS, ck_.nover); nd = n; lc_n = n; lc_form = T.form;
}
static uint8_t pg_vis;	/* $5F38, and whether this is the final chip */
static int last_;	/* player: a new game begins like a freshly loaded chip, see power() */
static void tile(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	int y = scanline > 239 ? 0 : scanline; const uint8_t *w; if (y < last_) frame(); last_ = y; if (!on) return;
	*at = *p0 = *p1 = 0; if (x >= 0 && x < 32) { uint8_t *c = out + (y * 32 + x) * 3; if (lc_blank) c[0] = c[1] = c[2] = 0; else { if (pano) paint(y, x, cell, fine); u_cell(&T, y, x, c); } if (y == 239 && x == 31 && !lc_end) lc_last(); w = c; *at = w[0]; *p0 = w[1]; *p1 = w[2]; }
}
static DECLFR(rd34) {
	switch (A & 63) { case 2: return pano ? 41 : 34; case 3: return 1; case 32: return sumv & 255; case 33: return sumv >> 8; case 34: return id - (final_ && on && ck_now() < PO_END); case 16: return final_ ? on : 0; case 37: ck_count(&lost, &late_, ck_now()); return final_ ? late_ : 0; case 46: ck_count(&lost, &late_, ck_now()); return lost + viol > 255 ? 255 : lost + viol; case 56: m14_info[3] = scanline; return !works(); }
	return A & 48 ? 0 : rd0(A);
}
/* the final chips: $5F38, bank of tiles and sprites during the picture */
#define PP_VIS pg_vis
#define PP_LOW pg_low
static uint8_t pg_low;
#include "ppuport.h"
static DECLFW(wr34) {
	int32_t v;
	switch (A & 63) {
	case 32: pa_set = V; return; case 33: pa_fy = V & 7; return;
	case 16: onr = V & 1; return; case 19: nr = V & 15; return; case 21: ck_count(&lost, &late_, ck_now()); lost = viol = late_ = 0; return; case 22: tp = (tp & 256) | V; return; case 23: tp = (tp & 255) | (V & 1) << 8; return;
	case 24: b_[0] = V; return; case 25: T.shade[tp & 511] = b_[0] | (V & 1) << 8; tp++; return; case 26: case 27: case 28: b_[(A & 63) - 26] = V; return; case 29: T.pair[tp & 63] = b_[0] | b_[1] << 8 | b_[2] << 16 | (uint32_t)V << 24; tp++; return;
	case 30: T.f1 = V * 2; return; case 31: T.plain = V * 2; return; case 48: xa = V & 63; return; case 52: xa = 256 | V; return; case 59: xa = 512 | V; return; case 49: case 50: b_[(A & 63) - 49] = V; return;
	case 51: case 53: steps_write(xa, b_[0] | ((A & 63) == 51 ? b_[1] << 8 | (V & 3) << 16 : V << 8 | (V & 128 ? 0x30000 : 0))); v = b_[0] | ((A & 63) == 51 ? b_[1] << 8 | (V & 3) << 16 : V << 8 | (V & 128 ? 0x30000 : 0)); 
		if (xa & 512) { int c = works(); mask[xa & 255] = v & 65535; if (c) { int a; for (a = 0; a < nr; a++) { int s = m14_run[16 * a + 13] >> 12 & 63; if (s & 32 && (s & 7) == (xa >> 5 & 7)) { if (final_) chip_note(CN_BUSY, 1); else if (viol < 255) viol++; break; } } }	/* a mask that no list uses may be written at any time */ xa = 512 | ((xa + 1) & 255); return; }
		if (final_) { if (works()) chip_note(CN_BUSY, 1); if (ck_word(xa, v & 0x3FFFF, put_word) && viol < 255) { viol++; chip_note(CN_WORD, 1); } xa = xa & 256 | ((xa & 256 ? xa + 1 & 255 : xa + 1 & 63)); return; }
		if (v & 0x20000) v -= 0x40000; if (xa & 256) { if (works() && viol < 255) viol++; m14_run[xa & 255] = v; xa = 256 | ((xa + 1) & 255); } else { if (xa == 44) T.r[12] = v; if (xa == 45) T.r[13] = v; xa = (xa + 1) & 63; } return;
	case 55: prg_ = V & 31; setprg16(0x8000, prg_); return; case 56: if (final_) { pg_vis = V & 63; setchr8(pg_vis); PPUCHRRAM = 0; } return; case 57: pg_low = V; return; case 58: wb = chip_window(V); return;
	case 63: if (m14_prof_n < LOGS) m14_prof[m14_prof_n++] = ((int64_t)timestampbase + timestamp) << 8 | V; return;
	}
	if (!(A & 48)) wr0(A, V);
}
static DECLFR(rram) { return wb ? ram[wb & 7][A & 8191] : 0xFF; }
static DECLFW(wram) { if (wb && wb != 8) ram[wb & 7][A & 8191] = V; }
static DECLFW(wsnd) { if (m14_snd_n < LOGS) m14_snd[m14_snd_n++] = frame_n << 17 | (A & 511) << 8 | V; }
extern CartInfo iNESCart;
static void restore(int v) { (void)v; setprg16(0x8000, prg_); setprg16(0xC000, 31); setchr8(pg_vis); PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEP("TABL", T); KEEP("ON  ", on); KEEP("ONR ", onr); KEEP("ID  ", id); KEEP("DRWN", drawn); KEEP("ND  ", nd); KEEP("NR  ", nr); KEEP("BUSY", busy); KEEP("VIOL", viol); KEEP("LOST", lost); KEEP("WBNK", wb); KEEP("BYTE", b_); KEEP("TP  ", tp); KEEP("XA  ", xa); KEEP("SUM ", sumv);
	KEEP("RUNS", m14_run); KEEP("MASK", mask); KEEP("STEP", steps_lost); KEEP("PRG ", prg_); KEEP("PGLO", pg_low); KEEP("PGVI", pg_vis); KEEP("LAST", last_); KEEP("PNUM", lc_n); KEEP("PFRM", lc_form); KEEP("PBLK", lc_blank); KEEP("PEND", lc_end); KEEP("DOTS", u_sh); AddExState(pend, m14_limit * sizeof *pend, 0, "PLST"); KEEP("WRAM", m14_ram);
	KEEP("STOR", store_); KEEP("CLCK", ck_); KEEP("LATE", late_); KEEP("DROP", drop_); KEEP("BLNK", blank_); KEEP("PASE", pa_set); KEEP("PAFY", pa_fy); KEEP("PAC0", pa_c0); m6_keep(); KEEPCHR(); GameStateRestore = restore;
}
static void power(void) {
	extern void (*chip_stop)(void); chip_stop = stopped; memset(&ck_, 0, sizeof ck_); late_ = 0; memset(drop_, 0, sizeof drop_); memset(blank_, 0, sizeof blank_); pa_set = pa_fy = 0; memset(&store_, 0, sizeof store_);
	last_ = 0; tp = xa = sumv = 0; memset(b_, 0, sizeof b_); memset(m14_run, 0, sizeof m14_run); memset(m14_used, 0, sizeof m14_used); memset(m14_mask, 0, sizeof m14_mask); memset(m14_mask_now, 0, sizeof m14_mask_now); memset(m14_info, 0, sizeof m14_info); lc_n = -1; lc_blank = 1; lc_end = lc_form = 0; id = 0; drawn = seen_work = 0; frame_n = 0;
	final_ = chip_final(&iNESCart); steps_lost = 0; pg_low = pg_vis = 0; pp_install(); m6_rd_wr_power(&rd0, &wr0); memset(out, 0, sizeof out); lc_n = -1; memset(&T, 0, sizeof T); { int n = iNESCart.battery ? iNESCart.SaveGameLen[0] : 0; memset((uint8_t *)ram + n, 0xA5, sizeof ram - n); } on = onr = id = nd = nr = busy = viol = wb = 0; lost = 0; T.r[12] = 131071; T.r[14] = 8; T.r[21] = 122;
	keep_(); prg_ = 0; setprg16(0x8000, 0); setprg16(0xC000, 31); SetReadHandler(0x5F00, 0x5F3F, rd34); SetWriteHandler(0x5F00, 0x5F3F, wr34); SetReadHandler(0x6000, 0x7FFF, rram); SetWriteHandler(0x6000, 0x7FFF, wram); SetWriteHandler(0x5400, 0x55FF, wsnd); m6_bg = tile;
}
void Mapper734_Init(CartInfo *info) { Mapper700_Init(info); info->Power = power; memset(m14_ram, 0xFF, chip_saves(info, m14_ram[0])); pano = 1; }
void *m14_state(void) { return &T; }
