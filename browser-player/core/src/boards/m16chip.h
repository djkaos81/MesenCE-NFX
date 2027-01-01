/* Mapper 740, NX-3DZ: depth on every dot, a painted distance behind the polygons.
   The picture is calculated in whole numbers as the chip does it (walkunit16.h). When the unit is done, clocks and disturbances are made up. The sound is only recorded.
   UNITNAME(x) gives every build its own names. GPL-2.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
#include "walkunit16.h"
void Mapper700_Init(CartInfo *info); extern int m6_fault; extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1);
extern int m6_snd_n; extern uint32_t m6_snd[]; extern int m6_prof_n; extern int64_t m6_prof[]; extern int32_t e_run[256]; extern uint16_t m16_mask[256]; extern uint8_t m16_ram[65536]; extern int m16_bad;
static utab T; static uint8_t out_[240 * 96], on, onr, id, lost, viol, runs, runr, busy, b_[4], scr, cb, drawn, nd, clip, nc; static uint16_t tp, xa, sum, got, ng; static int wb;
static int lc_n = -1, lc_form, lc_blank = 1, lc_end;       /* polygons of the picture to come, -1: none; see add_livecolours.py */
static void lc_last(void) { int i; uint16_t s = 0; for (i = 0; i < 240 * 96; i++) s = (uint16_t)((s << 1 | s >> 15) + out_[i]); sum = s ^ (m6_fault == 2 && (id & 255) == 200); lc_end = 1; }
/* the painting: shade 384 + 4 x row + value wherever no polygon lies (shade 0).  The console's own scroll gives column and line, $5F20 bank, page of columns and the last dots, $5F21 the fine line */
static uint8_t pa_set, pa_fy; static int pa_c0;
static void paint(int y, int x, int cell, int fine) {
	uint16_t *s = u_sh[y] + 8 * x; int i, row = cell >> 5 & 31, f = pa_set & 7, left; if (!x) pa_c0 = cell & 31; if (!(pa_set >> 6)) return;
	if (((y + pa_fy) & 7) != fine || row > 29) m16_bad |= 8; left = (pa_set >> 3 & 7) * 256 + pa_c0 * 8 + f - 16 + 1536;
	for (i = 0; i < 8; i++) if (!s[i]) {
		int q = 8 * x + i, d, k, l = row << 3 | fine; const uint8_t *m;	/* 33 columns are needed, 32 can be named: a few dots at one edge come from the other, */
		if (f < 4 && q > 255 - f) { q -= 256; l = l == 239 ? 0 : (l + 1) & 255; } else if (f >= 4 && q < 8 - f) { q += 256; l = l ? l - 1 : 239; }	/* and from the line after or before */
		d = (left + q) % 1536; m = CHRptr[0] + ((pa_set >> 6) << 17 | (d >> 8) << 14 | (l & 7) << 11 | (l >> 3) << 5 | (d >> 3 & 31)); k = 7 - (d & 7); s[i] = 384 + 4 * row + (m[0] >> k & 1) + 2 * (m[1024] >> k & 1);
	}
}
/* the chip's own steps, words 240 to 255 of the run memory: see add_steps.py */
static int steps_lost; static const int32_t steps_[16] = {0x3d2fb,0x3,0x212db,0x27f11,0x3c058,0x3,0x3c459,0xb,0x2c85a,0x27e4b,0x3f258,0x3,0x3f659,0xb,0x33a5a,0xfe4b};
static void steps_write(int xa, int32_t v) { if (xa < 256 ? xa > 63 : xa < 512 && xa > 256 + 239 && (v & 0x3FFFF) != steps_[xa & 15]) steps_lost = 1; }
static urec pend[512 * U_REC];	/* the polygons for the picture to come */ static uint8_t prg_;
static int final_;
int m16_place, m16_late, m16_over;	/* line at which the last record was complete (240 = not all were), late lines, polygons that found 128 others on their first line */
#define FETCH(first, i, p) u_fetch(CHRptr[0] + (((first) + ((i) >> 3) & 2047) >> 3) * 2048, ((first) + ((i) >> 3) & 7) * 8 + ((i) & 7), p)	/* group of eight polygons, 11 bits */
#include "polyorder.h"
static po_store store_; static int lost_, late_; static uint8_t drop_[256]; static int16_t blank_[240];
static int limit_ = 192;	/* records a picture: 192 */
#define SHARED (limit_ > 192)
#define PS_BOARD
#include "polystore.h"
static int works(void) { return final_ ? on && ck_now() < store_.done : on && scanline >= 0 && scanline < busy; }
/* the chip's own order and time.  What was not ready when the picture is over is missing */
static int in_order(urec *r) {
	static uint32_t id[4096]; int c = po_order(0, e_run, m16_mask, runs, T.r[12], T.r[13], CHRptr[0], pa_fy, &store_, id, 4096), j, a = -1, n = 0, k, cuts, most = store_.n;
	for (j = 0; j < c && n < most; j++) {
		const int32_t *R; upoly p; if (a != (int)(id[j] >> 16)) { a = id[j] >> 16; u_mix(e_run + 16 * a, e_run + 224, T.r); } R = e_run + 16 * a; FETCH(R[12], id[j] & 65535, &p);
		p.base = (p.base + R[14]) & 511; p.prio = (p.prio + (R[14] >> 9 & 511)) & 511; k = u_transform(&T, &p, r + n, &cuts); if (k > 0) n += k;
	}
	return n < most ? n : most;
}
static void put_word(int xa, int32_t v) { if (v & 0x20000) v -= 0x40000; if (xa & 256) e_run[xa & 255] = v; else if (xa == 44 || xa == 45) T.r[xa - 32] = v; }
/* the console has stopped drawing before the picture was over: what was not ready is missing in the next one */
static void places_after(void);
static void stopped(void) {
	int64_t now = ck_now(); int n = 0; ck_count(&lost_, &late_, now); ck_.tl = ck_.nlate; ck_.to = ck_.nover; if (!on || now > PO_END || !(ck_.miss || now < store_.done)) { ck_.miss = 0; return; }
	ck_.miss = 0; if (lost_ < 255) lost_++; chip_note(CN_STOP, 1); while (n < lc_n && store_.when[n] <= now) n++; if (SHARED && n < store_.n) { int i; if (n) store_.wa = (store_.place[n - 1] + 1) % 384; store_.n = n; for (i = 0; i < 384; i++) if (store_.fre[i] > now) store_.fre[i] = PO_NEVER; store_.ok = PO_NEVER; places_after(); } if (lc_n > n) lc_n = nd = n; store_.done = now;
}
static void begin(int shown) {	/* the console begins a picture: what becomes of the records that are shown */
	int i; ck_count(&lost_, &late_, PO_NEVER); if (ck_.pend) { ck_.pend = 0; put_word(ck_.xa, ck_.v); } ck_.since = timestampbase + timestamp; po_odd = id & 1; if (!SHARED) { memset(store_.place, 0, sizeof store_.place); for (i = 0; i < shown; i++) store_.place[i] = i; }
	ck_.nlate = ps_lines(pend, store_.place, shown, store_.fre, SHARED ? 384 : shown, 2, drop_, blank_, ck_.late); ck_.tl = ck_.to = ck_.nover = 0; for (m16_over = i = 0; i < shown; i++) m16_over += drop_[i] && pend[i].y[0] < 959; m16_late = ck_.nlate; if (m16_over) chip_note(CN_LINE, m16_over); if (m16_late) chip_note(CN_LATE, m16_late);
	u_drop = final_ ? drop_ : 0; u_blank = final_ ? blank_ : 0; store_.open = !SHARED; store_.limit = limit_; store_.n = store_.sent = store_.nw = 0; store_.ok = -PO_NEVER; store_.last = 0; store_.done = -PO_NEVER; if (SHARED && store_.fre[store_.wa] > 0) po_seek(&store_, -30000, PO_END);
}
static void places_after(void) {	/* what is left of the shown picture goes when the next one begins; the search for a place goes on */
	static uint8_t own[384]; int i; if (!SHARED || store_.ok <= PO_END) return; memset(own, 0, sizeof own); for (i = 0; i < store_.n; i++) own[store_.place[i]] = 1;
	for (i = 0; i < 384; i++) if (!own[i]) store_.fre[i] = PO_END + 4 + 2 * i; po_seek(&store_, PO_END + 1, PO_NEVER);
}
static void frame(void) {
	urec *r = pend; int i, k, a, n = 0, cuts, all = 0; uint16_t s = 0;
	on = onr;
	begin(lc_n < 0 ? 0 : lc_n);
	if (lc_n >= 0) { int now = T.form; T.form = lc_form; u_draw(&T, r, lc_n); T.form = now; } lc_blank = lc_n < 0; lc_end = 0; lc_n = -1; id++; drawn = nd; got = ng; clip = nc; nc = nd = 0; runs = steps_lost ? 0 : runr; if (!on) { ng = 0; return; }
	 T.form = 3;
	for (a = 0; a < runs; a++) {
		const int32_t *R = e_run + 16 * a; int cnt = R[13] & 1023, set = R[13] >> 12 & 63; u_mix(R, e_run + 224, T.r); if (cnt > 504) { m16_bad |= 1; chip_note(CN_LIST, 1); if (!final_) cnt = 504; else if (cnt > 512) cnt = 512; }
		for (i = 0; i < cnt; i++) { upoly p; int o = R[14] >> 9 & 511; if (set & 32 && !(m16_mask[(set & 7) * 32 + (i >> 4)] >> (i & 15) & 1)) continue; all++;
			FETCH(R[12], i, &p); p.base = (p.base + R[14]) & 511;
			p.prio = (p.prio + o) & 511;
			k = u_transform(&T, &p, r + n, &cuts); if (k < 0) { nc++; chip_note(CN_CORNERS, 1); } else n += k; if (n > 511 * U_REC - U_REC) n = 511 * U_REC - U_REC; }
	}
	ng = all; k = 16 + all / 3; busy = k > 240 ? 240 : k;
	if (steps_lost) { store_.all = 1; store_.done = 0; } else n = in_order(pend); ck_.miss = !store_.all; if (!store_.all) store_.done = PO_END; places_after(); ck_.nover = store_.sent > limit_ ? store_.sent - limit_ < 256 ? store_.sent - limit_ : 256 : 0;
	m16_place = store_.all ? (int)(store_.last / 3175) : 240; if (ck_.miss) chip_note(CN_LOAD, 1); if (ck_.nover) chip_note(CN_RECORDS, ck_.nover);
	if (n > limit_) { k = lost + n - limit_; lost = k > 255 ? 255 : k; n = in_order(pend); } nd = n; lc_n = n; lc_form = T.form;
}
static uint8_t pg_vis;	/* $5F38, and whether this is the final chip */
static int last_;	/* player: a new game begins like a freshly loaded chip, see power() */
static void tile(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	int y = scanline > 239 ? 0 : scanline; const uint8_t *w; if (y < last_) frame(); last_ = y; if (!on) return;
	*at = *p0 = *p1 = 0; if (x >= 0 && x < 32) { uint8_t *c = out_ + (y * 32 + x) * 3; if (lc_blank) c[0] = c[1] = c[2] = 0; else { 
		paint(y, x, cell, fine);
		u_cell(&T, y, x, c); } if (y == 239 && x == 31 && !lc_end) lc_last(); w = c; *at = w[0]; *p0 = w[1]; *p1 = w[2]; }
}
static DECLFR(rd) {
	switch (A & 63) {
	case 0: return 'M'; case 1: return '6'; case 2: return KIND_; case 3: return 1; case 14: return 0x5A; case 15: return 0xA5; case 56: return !works();
	case 34: return id - (final_ && on && ck_now() < PO_END); case 37: ck_count(&lost_, &late_, ck_now()); return final_ ? late_ : m6_fault == 3; case 46: { int v; ck_count(&lost_, &late_, ck_now()); v = lost_ + viol + (m6_fault == 8); return v > 255 ? 255 : v; }
	case 16: return final_ ? on : 0;
	}
	return 0;
}
static DECLFR(ram) { return wb ? m16_ram[(wb & 7) * 8192 + (A & 8191)] : 0x60; }
static DECLFW(ramw) { if (wb && wb != 8) m16_ram[(wb & 7) * 8192 + (A & 8191)] = V; else m16_bad |= 2; }
/* the final chips: $5F38, bank of tiles and sprites during the picture */
#define PP_VIS pg_vis
#define PP_LOW pg_low
static uint8_t pg_low;
#include "ppuport.h"
static DECLFW(wr) {
	int32_t v;
	switch (A & 63) {
	case 32: pa_set = V; return; case 33: pa_fy = V & 7; return;
	case 6: scr = V; return; case 16: onr = V & 1; return; case 19: runr = V & 15; return; case 21: lost = viol = 0;
		ck_count(&lost_, &late_, ck_now()); lost_ = late_ = 0;
		return; case 22: tp = (tp & 256) | V; return; case 23: tp = (tp & 255) | (V & 1) << 8; return;
	case 24: case 26: b_[0] = V; return; case 25: T.shade[tp & 511] = b_[0] | (V & 1) << 8; tp++; return; case 27: b_[1] = V; return; case 28: b_[2] = V; return; case 29: T.pair[tp & 63] = b_[0] | b_[1] << 8 | b_[2] << 16 | (uint32_t)V << 24; tp++; return;
	case 30: T.f1 = V * 2; return; case 31: T.plain = V * 2; return; case 48: xa = V & 63; return; case 52: xa = 256 | V; return; case 59: xa = 512 | V; return; case 49: b_[0] = V; return; case 50: b_[1] = V; return;
	case 51: case 53: steps_write(xa, b_[0] | ((A & 63) == 51 ? b_[1] << 8 | (V & 3) << 16 : V << 8 | (V & 128 ? 0x30000 : 0))); v = b_[0] | ((A & 63) == 51 ? b_[1] << 8 | (V & 3) << 16 : V << 8 | (V & 128 ? 0x30000 : 0)); 
		if (final_ && works()) { int c = 0, a; if (xa & 512) for (a = 0; a < runs; a++) c |= (e_run[16 * a + 13] >> 12 & 63) == 32 + (xa >> 5 & 7); if (!(xa & 512) || c) chip_note(CN_BUSY, 1); }	/* a mask that no list uses may be written at any time */
		if (final_ && !(xa & 512)) { if (ck_word(xa, v & 0x3FFFF, put_word) && viol < 255) { viol++; chip_note(CN_WORD, 1); } xa = (xa & 256) | (xa + 1 & (xa & 256 ? 255 : 63)); return; }
		if (v & 0x20000) v -= 0x40000;
		if (xa & 512) { if (works()) { int a, s = xa >> 5 & 7; for (a = 0; a < runs; a++) if ((e_run[16 * a + 13] >> 12 & 63) == 32 + s) m16_bad |= 4; } m16_mask[xa & 255] = v; } else if (xa & 256) { if (works() && viol < 255) viol++; e_run[xa & 255] = v; } else if (xa == 44 || xa == 45) T.r[xa - 32] = v; xa = (xa & 768) | ((xa + 1) & 255); return;
	case 55: prg_ = V & 31; setprg16(0x8000, prg_); return; case 56: if (final_) { pg_vis = V & 63; setchr8(pg_vis); PPUCHRRAM = 0; } return; case 57: pg_low = cb = V; return;
	case 58: wb = chip_window(V); return; case 63: if (m6_prof_n < 1 << 16) m6_prof[m6_prof_n++] = ((int64_t)timestampbase + timestamp) << 8 | V; return;
	}
}
static DECLFW(snd) { if (m6_snd_n < LOGS) m6_snd[m6_snd_n++] = (uint32_t)id << 17 | (A & 511) << 8 | V; }
extern CartInfo iNESCart;
static void restore(int v) { (void)v; setprg16(0x8000, prg_); setprg16(0xC000, 31); setchr8(pg_vis); PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEP("TABL", T); KEEP("ON  ", on); KEEP("ONR ", onr); KEEP("ID  ", id); KEEP("LOST", lost); KEEP("VIOL", viol); KEEP("RUNN", runs); KEEP("NR  ", runr); KEEP("BUSY", busy); KEEP("BYTE", b_); KEEP("SCR ", scr); KEEP("CB  ", cb); KEEP("DRWN", drawn); KEEP("ND  ", nd); KEEP("CLIP", clip); KEEP("NC  ", nc);
	KEEP("TP  ", tp); KEEP("XA  ", xa); KEEP("SUM ", sum); KEEP("GOT ", got); KEEP("NG  ", ng); KEEP("WBNK", wb); KEEP("RUNS", e_run); KEEP("MASK", m16_mask); KEEP("STEP", steps_lost); KEEP("PRG ", prg_); KEEP("PGLO", pg_low); KEEP("PGVI", pg_vis); KEEP("LAST", last_);
	KEEP("PNUM", lc_n); KEEP("PFRM", lc_form); KEEP("PBLK", lc_blank); KEEP("PEND", lc_end); KEEP("DOTS", u_sh); AddExState(pend, limit_ * sizeof *pend, 0, "PLST"); KEEP("WRAM", m16_ram); m6_keep(); KEEPCHR(); GameStateRestore = restore;
	KEEP("STOR", store_); KEEP("CLCK", ck_); KEEP("LATE", late_); KEEP("LOS2", lost_); KEEP("DROP", drop_); KEEP("BLNK", blank_); KEEP("PASE", pa_set); KEEP("PAFY", pa_fy); KEEP("PAC0", pa_c0);
}
static void power(void) {
	last_ = 0; { int n = iNESCart.battery ? iNESCart.SaveGameLen[0] : 0; memset(m16_ram + n, 0, sizeof m16_ram - n); if (chip_final(&iNESCart)) chip_fill(m16_ram + 8192, sizeof m16_ram - 8192); } keep_(); prg_ = 0; tp = sum = got = ng = 0; scr = drawn = nd = clip = nc = 0; memset(b_, 0, sizeof b_); memset(e_run, 0, sizeof e_run); memset(m16_mask, 0, sizeof m16_mask); lc_blank = 1; lc_end = lc_form = 0;
	pa_set = pa_fy = 0; { extern void (*chip_stop)(void); chip_stop = stopped; } memset(&store_, 0, sizeof store_); memset(&ck_, 0, sizeof ck_); lost_ = late_ = 0; memset(drop_, 0, sizeof drop_); memset(blank_, 0, sizeof blank_);
	final_ = chip_final(&iNESCart); steps_lost = 0; pg_low = pg_vis = cb = 0; pp_install(); setprg16(0x8000, 0); setprg16(0xC000, 31); SetReadHandler(0x8000, 0xFFFF, CartBR); SetReadHandler(0x6000, 0x7FFF, ram); SetWriteHandler(0x6000, 0x7FFF, ramw);
	memset(out_, 0, sizeof out_); lc_n = -1; memset(&T, 0, sizeof T); on = onr = id = lost = viol = runs = runr = busy = 0; wb = 0; xa = 0; m6_snd_n = 0; m16_bad = 0; T.r[12] = 131071; T.r[14] = 8; T.r[21] = 122;
	SetReadHandler(0x5F00, 0x5F3F, rd); SetWriteHandler(0x5F00, 0x5F3F, wr); SetWriteHandler(0x5400, 0x55FF, snd); m6_bg = tile;
}
void INIT_(CartInfo *info) {
	Mapper700_Init(info); info->Power = power; memset(m16_ram, 0xFF, chip_saves(info, m16_ram)); }
