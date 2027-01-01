/* r1chip.h: the whole picture side of NX-SS: lists, merge, panorama, strips.  The scaler is r1model.h, the road unit comes from outside (road_real.h).  SPDX-License-Identifier: GPL-2.0-or-later
   R1_WALK(user, n, distance[], x[], height[], sx[], line[], clip[], ok[])   R1_ROAD(user, y, q[256]) -> 1 = a line of the road, q = {set 3, value 2}   r1c_picture at the end of the picture before, then r1c_line(0..239); strip[t] = {palette, plane 0, plane 1} */
#include "r1model.h"
typedef struct { r1 e; union { void *user; uint64_t user_place; }; uint64_t obj[128]; uint16_t num[8]; int objects, ready, noroad; int fx, col0, scrp, row0, stride, f0, row, sc, f; uint8_t cell[34]; uint8_t strip[34][3]; uint8_t want[240][272]; int shown, behind; } r1c;
static int r1_sx(int v, int b) { return v >> (b - 1) & 1 ? v - (1 << b) : v; }
static void r1c_picture(r1c *c) {           /* the blank: with new lists the parts are made again, else they stay */
	int ri, rn, mi, mn, cam; if (!c->ready) return; c->ready = 0; c->e.np = 0; c->e.objs = c->e.gone = 0; c->shown = c->behind = 0;
	c->fx = c->num[3] >> 5 & 7; c->col0 = c->num[3] & 31; c->scrp = c->num[4] >> 5 & 31; c->row0 = c->num[4] & 31; c->stride = c->num[5] >> 11; c->f0 = c->num[5] & 7;
	ri = c->num[0] & 127; rn = c->num[0] >> 8 & 127; mn = c->num[1] & 63; mi = (c->num[1] >> 8 & 63) ^ 48; cam = c->num[2];
	{ int n = 0, k, sc[160], S[160], X[160], H[160], A[160], V[160], M_[160], sx[160], li[160], cl[160], ok[160], s2[160], x2[160], h2[160], a2[160], b2[160], c2[160], o2[160], m = 0;
	while (rn || mn) { uint64_t r = c->obj[ri], a = c->obj[(mi & 63) * 2], b = c->obj[(mi & 63) * 2 + 1]; int dr = (int)((r & 4095) << 4) - cam & 65535, scr = (int)(b >> 17 & 1), dm = scr ? (int)(a & 65535) : (int)(a & 65535) - cam & 65535, kr = dr >= 0xF000 ? 0 : dr, km = dm >= 0xF000 ? 0 : dm, tm = mn && (!rn || km <= kr);
		if (tm) { mi++; mn--; if (!(b >> 18 & 1) || dm >= 0xF000) { c->behind++; continue; } sc[n] = scr; S[n] = dm; X[n] = r1_sx(a >> 16 & 65535, 16); H[n] = scr ? r1_sx((int)(b >> 9 & 255) | (int)(b >> 19 & 3) << 8, 10) : r1_sx(b >> 9 & 255, 8); A[n] = (int)(b & 511); V[n] = (int)(a >> 32 & 7); M_[n] = (int)(a >> 35 & 1); }
		else { ri = ri == 95 ? 0 : ri + 1; rn--; if (!(r >> 35 & 1) || dr >= 0xF000) { c->behind++; continue; } sc[n] = 0; S[n] = dr; X[n] = r1_sx(r >> 12 & 1023, 10) * 64; H[n] = 0; A[n] = (int)(r >> 22 & 511); V[n] = (int)(r >> 32 & 7); M_[n] = (int)(r >> 31 & 1); }
		n++; }
	for (k = 0; k < n; k++) if (!sc[k]) { s2[m] = S[k]; x2[m] = X[k]; h2[m] = H[k]; m++; }
	R1_WALK(c->user, m, s2, x2, h2, a2, b2, c2, o2);
	for (k = m = 0; k < n; k++) { if (sc[k]) { sx[k] = r1_sx(X[k] & 4095, 12); li[k] = H[k]; cl[k] = 240; ok[k] = 1; } else { sx[k] = a2[m]; li[k] = b2[m]; cl[k] = c2[m]; ok[k] = o2[m]; m++; } if (ok[k]) { r1_put(&c->e, sx[k], li[k], cl[k], S[k], A[k], V[k], M_[k]); c->shown++; } } }
}
static void r1c_map(r1c *c, int pre) { int t; for (t = 0; t < 34; t++) { int x = c->col0 + t, a = 0x3C0 | (c->row >> 2) << 3 | (x & 31) >> 2;
	if (pre || c->f == 7) c->cell[t] = c->e.chr[((c->sc ^ (x >> 5 & 1)) << 4 | (c->row & 3) << 2 | (x & 3)) << 10 | a];
	else c->cell[t] = (c->cell[t] & 0xCF) | (c->e.chr[((c->cell[t] & 15) << 5 | (c->row & 3) << 3 | (c->f + 1)) << 10 | a] >> 2 * (x & 3) & 3) << 4; } }
static void r1c_step(r1c *c, int pre) { if (pre) c->f = c->f0; else c->f = (c->f + 1) & 7; if (pre || c->f == 0) { if (c->row == 29) { c->row = 0; c->sc = (c->sc + c->stride) & 31; } else c->row++; } }
static void r1c_begin(r1c *c) { int np = c->e.np, o = c->e.objs, g = c->e.gone; r1_begin(&c->e, c->f0); c->e.np = np; c->e.objs = o; c->e.gone = g; c->row = c->row0; c->sc = c->scrp; r1c_map(c, 1); r1c_step(c, 1); }
static long r1c_open;     /* dots of the road that let the panorama through, for the tests */
static void r1c_line(r1c *c, int d) {
	int t, i; uint8_t q[256], col[8]; int below = R1_ROAD(c->user, d, q) && !c->noroad; if (below) for (i = 0; i < 256; i++) r1c_open += q[i] == 7; r1_line(&c->e, d);
	for (t = 0; t < 34; t++) { int x = c->col0 + t, e = c->cell[t], a = c->row << 5 | (x & 31), sh = e & 15, lo = 0, hi = 0, s; if (sh != 15) { lo = c->e.chr[(sh << 4 | c->f << 1) << 10 | a]; hi = c->e.chr[(sh << 4 | c->f << 1 | 1) << 10 | a]; }
		for (i = 0; i < 8; i++) { int px = t * 8 - c->fx + i, in = px >= 0 && px < 256, o = in && c->objects ? c->e.lb[px] : 0; col[i] = o & 3 ? o & 127 : below && q[px & 255] != 7 ? ((o >> 7 ? 12 : 20) + (q[px & 255] >> 2)) << 2 | (q[px & 255] & 3) : (28 | (e >> 4 & 3)) << 2 | (hi >> (7 - i) & 1) << 1 | (lo >> (7 - i) & 1); c->want[d][t * 8 + i] = col[i]; }
		s = r1_strip(&c->e, col, 0); c->strip[t][0] = s >> 16; c->strip[t][1] = s & 255; c->strip[t][2] = s >> 8 & 255; }
	r1c_map(c, 0); r1c_step(c, 0); }
static uint16_t r1c_sum(const r1c *c, int d, uint16_t s) { int t, k; for (t = 0; t < 33; t++) for (k = 0; k < 3; k++) if (d || t != 2) s = (uint16_t)((s << 1 | s >> 15) + c->strip[t][k]); return s; }
