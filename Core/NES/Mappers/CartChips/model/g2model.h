/* g2model.h: the 2D chip (hdl/mapper_g2.v) in whole numbers, line by line.  SPDX-License-Identifier: GPL-2.0-or-later
   g2_begin at the start of a picture, g2_line(d) in the order d = 0 to 239: objects of line d, then the strips of line d.  strip[t] = {palette, plane 0, plane 1}, t = 0 to 33, t * 8 - fx is the first dot */
#include <stdint.h>
#include <string.h>
typedef struct {
	int lead, room_; /* first group of 8 whose objects lie relative to its first object, 0 = none; from build 6 on.  Before the list, so that saved states keep their size; restore() works it out again */
	union { const uint8_t *chr; uint64_t chr_place; }; uint16_t list[2][512], res[2048]; uint64_t tab[128]; uint8_t own[384]; int shown, ready, objects, on;          /* registers and memories */
	int count, fx, col0, scr, scrp, row0, stride, f0, deep[4], va, vb, split, cut, fx2, col2, scr2;                                       /* numbers of the picture shown */
	uint64_t freeslots; uint8_t state[256]; uint16_t rows[64][8][2]; uint32_t q[2][34]; int qn[2], act; uint16_t stage[2][34][2]; uint16_t lb[2][256]; uint8_t cell[34]; int row, sc, f;
	int final, xon, page, turn;       /* own x of every line (word 511 of the list, table 3) */ struct { uint8_t dot[272], cell[34], pal[272]; } bg[2]; int from; /* first line of the turning background, 0 = none */ int shift, band, cur, place;
	int px, mx;                /* this picture's change of palette sheet and of map screen */
	int dropped, most, late, clocks, busiest, id; uint8_t strip[34][3]; int spots[240], reads[240];                  /* reports; spots: dots of objects on each line, reads: rows read */
} g2;
#ifdef G2_FRINGE
int g2_lostat[16][240];
#define G2_LOST(d, z) g2_lostat[z][d]++
#else
#define G2_LOST(d, z)
#endif
#ifdef G2_LB
uint16_t g2_lb[240][256];                          /* what the objects gave each dot: depth * 32 + colours * 4 + value; for tests */
#endif
static int g2_s(int v, int b) { return v & 1 << (b - 1) ? v - (1 << b) : v; }
static void g2_reset(g2 *c, const uint8_t *chr) { memset(c, 0, sizeof *c); c->chr = chr; }
static void g2_numbers(g2 *c) {
	const uint16_t *w = c->list[c->shown] + 504; int i; c->count = w[0] >> 8 & 127; c->fx = w[0] >> 5 & 7; c->col0 = w[0] & 31; c->scr = w[1] >> 10 & 31; c->scrp = w[1] >> 5 & 31; c->row0 = w[1] & 31;
	c->stride = w[2] >> 11; c->f0 = w[2] & 7; for (i = 0; i < 4; i++) c->deep[i] = w[3] >> 4 * i & 15; c->va = w[4] >> 10 & 3; c->vb = w[4] >> 8 & 3; c->split = w[4] & 255; c->lead = c->final > 1 ? w[4] >> 12 : 0; c->scr2 = w[5] >> 8 & 31; c->fx2 = w[5] >> 5 & 7; c->col2 = w[5] & 31; c->cut = w[6] & 255; c->from = c->final ? w[6] >> 8 : 0; c->xon = c->final && w[7] >> 15; c->page = w[7] >> 8 & 1; c->turn = w[7] & 255;
}
static void g2_swap(g2 *c) { if (!c->ready) return; c->ready = 0; c->shown ^= 1; memcpy(c->list[c->shown ^ 1], c->list[c->shown], 1024); g2_numbers(c); }
static int g2_scr(g2 *c, int x, int low) { return ((low ? c->scr2 : c->sc) + (x >> 5 & 3)) & 31; }          /* low: below the line where x changes */
static void g2_maprow(g2 *c, int pre, int low) {        /* the reads before the attribute reads of a line: map of the next row, or the palettes of the next line */
	int t; for (t = 0; t < 34; t++) { int x = (low ? c->col2 : c->col0) + t, a = 0x3C0 | (c->row >> 2) << 3 | (x & 31) >> 2;
		if (pre || c->f == 7) c->cell[t] = c->chr[((g2_scr(c, x, low) ^ c->mx) << 4 | (c->row & 3) << 2 | (x & 3)) << 10 | a];
		else c->cell[t] = (c->cell[t] & 0xCF) | (c->chr[(((c->cell[t] & 15) ^ c->px) << 5 | (c->row & 3) << 3 | (c->f + 1)) << 10 | a] >> 2 * (x & 3) & 3) << 4; }
}
static void g2_step(g2 *c, int pre) { if (pre) c->f = c->f0; else c->f = (c->f + 1) & 7; if (pre || c->f == 0) { if (c->row == 29) { c->row = 0; c->sc = (c->sc + c->stride) & 31; } else c->row++; } }
static void g2_begin(g2 *c) {
	c->freeslots = ~0ull; memset(c->state, 0, sizeof c->state); c->qn[0] = c->qn[1] = 0; c->dropped = c->most = c->busiest = 0; c->band = 0; c->cur = -1; c->place = 0; c->row = c->row0; c->sc = c->scrp; c->id++; memset(c->lb, 0, sizeof c->lb);
	g2_maprow(c, 1, 0); g2_step(c, 1);
}
#ifdef G2_READS
int g2_reads;                                                            /* most reads that a line wanted for its objects, 34 are possible; whoever looks sets it to 0 */
#endif
static int g2_y(const g2 *c, int n) { const uint16_t *l = c->list[c->shown]; return g2_s((l[4 * n] + (c->lead && n >> 3 >= c->lead && n & 7 ? l[4 * (n & ~7)] : 0)) & 511, 9); }
static int g2_x(const g2 *c, int n) { const uint16_t *l = c->list[c->shown]; return g2_s((l[4 * n + 1] + (c->lead && n >> 3 >= c->lead && n & 7 ? l[4 * (n & ~7) + 1] : 0)) & 511, 9); }
static void g2_objects(g2 *c, int d) {
	int fcl = (c->f0 + d) & 7, i, k, n, drawn = 0; uint32_t *q = c->q[d & 1]; uint16_t *lb = c->lb[d & 1]; int clk = d ? 5 + 2 * c->qn[d & 1] : 264; static const int LIMIT = 3170;
	if (d >= 2) for (i = 0; i < c->qn[d & 1]; i++) for (k = 0; k < 2; k++) c->rows[q[i] >> 14 & 63][(c->f0 + d - 2) & 7][k] = c->stage[d & 1][i][k];      /* what line d - 2 read; its list is overwritten now */
	int was = d ? c->act : 0, fresh = 0, trial = c->final > 1, plane = c->from && d >= c->from; if (plane && trial) clk += 32; c->act = 0; c->qn[d & 1] = 0; c->spots[d] = 0;
	for (n = 0; n < c->count; n++) { const uint16_t *w = c->list[c->shown] + 4 * n; int dy = d - g2_y(c, n), h = w[0] >> 9, up = w[2] >> 15, e = dy + 2, want = up ? (h - fcl) & 7 : fcl, r = e + ((want - e) & 7), qq = up ? h - r : r, s, cols = n < 8 ? (w[3] >> 7 & 31) + 1 : 1, k2, u;
		int twin = trial && n > 8 && g2_y(c, n - 1) == g2_y(c, n) && w[-4] >> 9 == h && !((w[-2] ^ w[2]) & 0xBFFF) && !(w[-1] >> 14) ? c->state[n - 1] : 0; if (!(twin & 64)) twin = 0;
		clk += 3; if (dy < -9) continue; if (dy > h && dy != h + 1) continue; if (w[3] >> 14 & 1) continue; clk += 3;
		for (k2 = 0; k2 < cols; k2++) { int far = n < 8 && !(w[3] & 64) ? (((w[3] & 63) + k2) & (63 >> (w[3] >> 12 & 3))) * ((h >> 3) + 1) : 0; u = k2 ? 128 | (n & 7) << 4 | ((k2 - 1) & 15) : n; s = c->state[u]; clk += 2 + 2 * (k2 > 0);
		if (dy > h) { if (s & 64) c->freeslots |= 1ull << (s & 63); if (s & 64 || trial) c->state[u] = 0; continue; } if (w[3] >> 15) continue; clk++;
		if (s & 64 && s == twin) continue; /* its rows are read by the object before it */
		if (s & 64 && (up ? e : r) < h) c->act++;
		if (r < 0 || r > h) continue;
		if (!s && twin) { c->state[u] = twin; continue; }
		if (!s) { if (!c->freeslots || was + fresh >= 34) { c->state[u] = 128; if (c->dropped < 255) c->dropped++; G2_LOST(d, w[1] >> 12); continue; } for (i = 0; !(c->freeslots >> i & 1); i++); c->freeslots &= ~(1ull << i); fresh++; c->act++; s = c->state[u] = 64 | i; }
		if (s & 64) q[c->qn[d & 1]++] = (uint32_t)(s & 63) << 14 | (((w[2] & 16383) + far + (qq >> 3)) & 16383); } }
#ifdef G2_READS
	if (was + fresh > g2_reads) g2_reads = was + fresh;
#endif
	for (n = 0; n < c->count; n++) { const uint16_t *w = c->list[c->shown] + 4 * n; int dy = d - g2_y(c, n), h = w[0] >> 9, x0 = g2_x(c, n), z = w[1] >> 12, row, s, cols = n < 8 ? (w[3] >> 7 & 31) + 1 : 1, k2; const uint16_t *p;
		clk += 3; if (dy < 0 || dy > h) continue; clk += 2; if (w[3] >> 14 & 1) continue; row = w[2] >> 15 ? h - dy : dy;
		for (k2 = 0; k2 < cols; k2++, x0 += 16) { int far = n < 8 && !(w[3] & 64) ? (((w[3] & 63) + k2) & (63 >> (w[3] >> 12 & 3))) * ((h >> 3) + 1) : 0; s = c->state[k2 ? 128 | (n & 7) << 4 | ((k2 - 1) & 15) : n]; clk += 2 + (k2 > 0);
		if (w[3] >> 15) p = c->res + (((w[2] + far + (row >> 3)) & 127) << 4 | (row & 7) << 1); else if (s & 64 && d > 8) p = c->rows[s & 63][row & 7]; else continue;
		if (w[3] >> 15 && plane && trial && clk < 1058) clk = 1058; clk += 17; if (clk > LIMIT) { if (c->late < 255) c->late++; goto full; } drawn++; c->spots[d] += 16;
		for (i = 0; i < 16; i++) { int x = x0 + i, u = w[2] >> 14 & 1 ? 15 - i : i, b = 7 - (u & 7), v = (p[u >> 3] >> (8 + b) & 1) << 1 | (p[u >> 3] >> b & 1); if (x < 0 || x > 255 || !v) continue; if (!(lb[x] & 3) || z > lb[x] >> 5) lb[x] = z << 5 | (w[1] >> 9 & 7) << 2 | v; } } }
full:
	if (drawn > c->most) c->most = drawn; if (clk > c->busiest) c->busiest = clk; c->clocks = clk;
}
/* the chip's checksum of a picture: every attribute and pattern byte of tiles 0 to 32 of lines 0 to 239.  Strip 2 of line 0 does not count: every second picture has no idle dot there and the strip no background */
static uint16_t g2_sum(const g2 *c, int d, uint16_t s) { int t, k; for (t = 0; t < 33; t++) for (k = 0; k < 3; k++) if (d || t != 2) s = (uint16_t)((s << 1 | s >> 15) + c->strip[t][k]); return s; }
#ifdef G2_FRINGE
uint8_t g2_want[240][272], g2_got[240][272], g2_from[240][272];          /* for the count of wrong dots: palette * 4 + value that a dot should have and has; depth * 4 + value of the object it comes from, 128: background */
#endif
static void g2_place(g2 *c, int d) {        /* how far to the right line d takes its background: table 3 holds 0-255 a byte a line, 256-383 two pages of eight bands {first line, place 16, step 16, 1 = with the byte of the line} */
	const uint8_t *b = c->own + 256 + 64 * c->page, *q; c->shift = 0; if (!c->xon) return; q = b + 8 * (c->band & 7);
	if (*q == d) { c->cur = c->band++ & 7; c->place = q[1] | q[2] << 8; } else if (c->cur >= 0) { q = b + 8 * c->cur; c->place = (c->place + (q[3] | q[4] << 8)) & 0xFFFF; }
	if (d > 1) c->shift = ((c->place >> 8) + (c->cur >= 0 && b[8 * c->cur + 5] & 1 ? c->own[(d + c->turn) & 255] : 0)) & 255;
}
static void g2_plane(g2 *c, int d) {        /* hdl/g2_plane.v */
	const uint16_t *w = c->list[c->shown] + 496, *m = c->res; int k, x, s = c->own[2 * (d & 127)] | c->own[2 * (d & 127) + 1] << 8; int32_t a[2], e[2];
	for (k = 0; k < 2; k++, w += 4) { int t = (int16_t)((int16_t)w[1] + (d * (int16_t)w[0] >> 9)); a[k] = (int32_t)(((int64_t)s * t >> 6) + ((uint32_t)w[2] << 4)) & 0xFFFFF; e[k] = (int64_t)s * (int16_t)w[3] >> 15; }
	for (x = 0; x < 256; x++) { int u = a[0] >> 10, v = a[1] >> 10, f, b, t; f = m[(v >> 6) << 3 | u >> 7] >> 8 * (u >> 6 & 1) & 63; b = m[512 | f << 3 | (v >> 4 & 3) << 1 | (u >> 5 & 1)] >> 8 * (u >> 4 & 1) & 255;
		t = m[128 | (b & 63) << 1 | (v >> 3 & 1)] >> 8 * (u >> 3 & 1) & 255; t = m[t << 3 | (v & 7)] >> (7 - (u & 7)); c->bg[d & 1].dot[x] = (t >> 8 & 1) << 1 | (t & 1); c->bg[d & 1].pal[x] = b >> 6;
		a[0] = (a[0] + e[0]) & 0xFFFFF; a[1] = (a[1] + e[1]) & 0xFFFFF; }
	for (x = 0; x < 32; x++) c->bg[d & 1].cell[x] = 64;
}
static void g2_line(g2 *c, int d) {
	int t, i, j, low = c->cut && d >= c->cut, dark = c->cut && (d == c->cut || d == c->cut - 1), fx = low ? c->fx2 : c->fx; uint16_t *lb = c->lb[d & 1]; int plane = c->from && d >= c->from, near = c->from && d >= c->from - 1, delay = c->xon && d > 1 && !near; g2_objects(c, d); g2_place(c, d); if (near) c->shift = 0; c->reads[d] = c->qn[d & 1];
	for (t = 0; t < 34; t++) { int x = (low ? c->col2 : c->col0) + t, e = c->cell[t], a = c->row << 5 | (x & 31), sh = e & 15, lo = 0, hi = 0;
		if (sh != 15) { lo = c->chr[(sh << 4 | c->f << 1) << 10 | a]; hi = c->chr[(sh << 4 | c->f << 1 | 1) << 10 | a]; }
		if (plane) continue; c->bg[d & 1].cell[t] = e; for (i = 0; i < 8; i++) c->bg[d & 1].pal[8 * t + i] = e >> 4 & 3, c->bg[d & 1].dot[8 * t + i] = (hi >> (7 - i) & 1) << 1 | (lo >> (7 - i) & 1); }
	if (plane) g2_plane(c, d);
	for (t = 0; t < 34; t++) { int cost[4] = {0}, lo_[4] = {0}, hi_[4] = {0}, best = 0, va = d >= c->split ? c->vb : c->va;
		for (i = 0; i < 8; i++) { int px = t * 8 - fx + i, from = t * 8 + i + c->shift, e, fr, v, o = px >= 0 && px < 256 ? lb[px] : 0, col; uint64_t T;
			if (from >= 512) from -= 256; if (from >= 272) from -= 256; e = c->bg[(d ^ delay) & 1].cell[from >> 3]; fr = c->deep[e >> 6]; v = dark ? 0 : c->bg[(d ^ delay) & 1].dot[from];
			col = c->objects && !dark && o & 3 && ((!v && !(e & 64)) || o >> 5 > fr) ? o & 31 : v ? c->bg[(d ^ delay) & 1].pal[from] << 2 | v : 0; if (px < 0 || px > 255) col = 0          /* beyond the edge of the picture: black, so that nobody's unseen colour chooses the palette */; T = c->tab[va << 5 | col];
#ifdef G2_FRINGE
			{ int w = 0; for (j = 1; j < 4; j++) if ((T >> 9 * j & 127) < (T >> 9 * w & 127)) w = j; g2_want[d][t * 8 + i] = w << 2 | (T >> (9 * w + 7) & 3); g2_from[d][t * 8 + i] = c->objects && !dark && o & 3 && ((!v && !(e & 64)) || o >> 5 > fr) ? (o >> 5) << 2 | (o & 3) : 128 | v; }
#endif
			for (j = 0; j < 4; j++) { int b = T >> (9 * j + 7) & 3; cost[j] += T >> 9 * j & 127; lo_[j] = lo_[j] << 1 | (b & 1); hi_[j] = hi_[j] << 1 | b >> 1; } }
		for (j = 1; j < 4; j++) if (cost[j] < cost[best]) best = j; c->strip[t][0] = best; c->strip[t][1] = lo_[best]; c->strip[t][2] = hi_[best];
#ifdef G2_FRINGE
		for (i = 0; i < 8; i++) g2_got[d][t * 8 + i] = best << 2 | (hi_[best] >> (7 - i) & 1) << 1 | (lo_[best] >> (7 - i) & 1);
#endif
	}
#ifdef G2_LB
	memcpy(g2_lb[d], lb, 512);
#endif
	memset(lb, 0, 512); g2_maprow(c, 0, low); g2_step(c, 0);
	for (i = 0; i < c->qn[d & 1]; i++) for (j = 0; j < 2; j++) { int b = c->q[d & 1][i] & 16383, A = (b >> 6) << 11 | (b & 63) << 4 | j << 3 | ((c->f0 + d) & 7); c->stage[d & 1][i][j] = c->chr[A] | c->chr[A | 1024] << 8; }
}
