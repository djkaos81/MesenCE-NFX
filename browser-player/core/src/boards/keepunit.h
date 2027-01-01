/* The dungeon unit of mapper 710 in whole numbers: what dg_cast.v, dg_texline.v, dg_pics.v and dg_pixel.v do, bit by bit. GPL-2.0-or-later */
#include <stdint.h>
#include <string.h>
#define K_SN 1152
#define K_AT(a) ((a) < K_SN ? (a) : K_SN + 63)	/* there is no memory beyond; what the chip reads there is not defined */
typedef struct {
	uint16_t map[1024]; uint64_t type[32]; uint8_t tex[8192]; uint16_t colour[256], shade[512]; uint32_t pair[64]; uint32_t list[2][128];	/* what the program writes */
	const uint8_t *chr;	/* 512 KB of picture memory */
	uint64_t l[K_SN + 64]; int start[256], used, twin, full, rows_over, runs, steady, crowd, own, fig /* 716: words 0 to 63 in the form of the figure unit */; int64_t clocks;	/* lists of the last picture */
} kunit;
typedef struct { int ex, ez, ey, dx0, dz0, sx, sz, k, kinv, y0, fog0, fog1, drift, detail, coarse, count; } keye;
static int k_sx(uint32_t v, int bits) { return (int)(v << (32 - bits)) >> (32 - bits); }
static void k_eye(const uint32_t *w, keye *e) {
	e->ex = w[0] & 0x1FFF; e->ez = w[1] & 0x1FFF; e->ey = k_sx(w[2], 10); e->dx0 = k_sx(w[3] << 18 | w[4], 24); e->dz0 = k_sx(w[5] << 18 | w[6], 24); e->sx = (int16_t)w[7]; e->sz = (int16_t)w[8];
	e->k = w[9] & 1023; e->kinv = w[10] & 0xFFFF; e->y0 = k_sx(w[11], 10); e->fog0 = w[12] & 0xFFFF; e->fog1 = w[13] & 255; e->drift = w[14] & 15; e->detail = w[14] >> 4 & 3; e->coarse = w[14] >> 6 & 1;	/* the last two only in mapper 712 */ e->count = w[15] & 31;
}
#define TF(t, hi, lo) ((int)((t) >> (lo) & ((1u << ((hi) - (lo) + 1)) - 1)))
static int k_adir(int v) { int s = v >> 7 & 0xFFFF; if (v < 0) s = -s & 0xFFFF; return s < 40 ? 40 : s; }
static int k_quot(uint32_t n, uint32_t d) { uint32_t q = n / d; return q > 65535 ? 65535 : (int)q; }
static void k_put(kunit *u, int kind, int y, int tex, int ramp, int data) {
	if (u->used < K_SN) u->l[u->used] = (uint64_t)(kind << 8 | y) << 24 | tex << 21 | ramp << 17 | (data & 0x1FFFF); if (u->used >= K_SN - 34) u->full = 1; else u->used++;
}
#ifndef K_LEAVE	/* steady (713): one ray for two dots stays until the full picture surely fits; before, a few crowded views changed with every picture */
#define K_LEAVE 352
#define K_TIGHT 48
#endif
static void k_cast(kunit *u, const keye *e) {
	int x, ax = e->dx0, az = e->dz0, second = 0, n = u->used, pair0 = 0; u->twin = n > (u->twin ? (u->steady ? K_LEAVE : 400) : 800) || (u->steady && u->twin && u->crowd) || e->coarse; u->crowd = 0; u->full = 0; u->used = 0; u->clocks = 0;
	for (x = 0; x < 256; x++) {
		int i, j, top = 0, bot = 240, ln = 0, steps = 0, dtx, dtz, tx, tz, t, side, done = 0; uint64_t c, m;
		if (second) { u->start[x] = pair0; second = 0; ax = k_sx(ax + e->sx, 24); az = k_sx(az + e->sz, 24); if (n > 2 * x + K_TIGHT) u->crowd = 1; if (n > 4 * x + 120) u->twin = 1; continue; }
		u->start[x] = pair0 = u->used; i = e->ex >> 8; j = e->ez >> 8; u->clocks += 56;
		dtx = k_quot(2097152, k_adir(ax)); dtz = k_quot(2097152, k_adir(az)); tx = dtx * (ax < 0 ? e->ex & 255 : 256 - (e->ex & 255)) >> 8 & 0xFFFF; tz = dtz * (az < 0 ? e->ez & 255 : 256 - (e->ez & 255)) >> 8 & 0xFFFF;
		c = u->type[u->map[j << 5 | i] & 31];
		while (!done) {
			int solid, need, iz, q; side = tz < tx; t = side ? tz : tx; steps = (steps + 1) & 63; u->clocks += 6;
			if (side) { j = (az < 0 ? j - 1 : j + 1) & 31; tz = (tz + dtz) > 65535 ? 65535 : tz + dtz; } else { i = (ax < 0 ? i - 1 : i + 1) & 31; tx = (tx + dtx) > 65535 ? 65535 : tx + dtx; }
			m = u->type[u->map[j << 5 | i] & 31]; if (steps == 31) m |= (uint64_t)1 << 35; solid = m >> 35 & 1; need = solid || (m & 0x7FFF) != (c & 0x7FFF) || TF(m, 31, 22) != TF(c, 31, 22);
			if (need) {
				int cf = k_sx(TF(c, 6, 0), 7) * 2, mf = k_sx(TF(m, 6, 0), 7) * 2, cc = TF(c, 14, 7), mc = TF(m, 14, 7), ramp = TF(m, 18, 15) == 15 ? 4 | TF(c, 28, 28) : TF(m, 18, 15), roof = TF(c, 28, 28) ? 8 : 7, wall = 2 | side, was;
				iz = k_quot(4194303, t < 64 ? 64 : t); iz = (int)((int64_t)iz * e->k >> 10 & 0xFFFF); u->clocks += 28;
				for (q = 0; q < 4; q++) {
					int h = (q == 0 ? cf : q == 1 ? cc : q == 2 ? mf : mc) - e->ey, yy = e->y0 + k_sx((uint32_t)(((int64_t)32 - (int64_t)iz * h) >> 6), 22), yl = yy < 0 ? 0 : yy > 240 ? 240 : yy, cb = yl < top ? top : yl > bot ? bot : yl; was = top >= bot; u->clocks += 4;
					if (q == 0 && cb < bot) { u->l[K_SN - 32 + ln] = (uint64_t)bot << 24 | TF(c, 31, 29) << 21 | TF(c, 25, 22) << 17 | ((cf - e->ey) & 0x1FFFF); if (ln < 31) ln++; bot = cb; }
					if (q == 1) { if (cb > top) { k_put(u, 1, cb, 3, roof, cc - e->ey); top = cb; } if (solid) { u->clocks++; if (top < bot) k_put(u, wall, bot, TF(m, 21, 19), ramp, (t >> 4) << 5); top = bot; break; } }
					if (q == 2 && mf > cf && cb < bot) { u->l[K_SN - 32 + ln] = (uint64_t)(wall << 8 | bot) << 24 | TF(m, 21, 19) << 21 | ramp << 17 | (t >> 4) << 5; if (ln < 31) ln++; bot = cb; }
					if (q == 3 && mc < cc && cb > top) { k_put(u, wall, cb, TF(m, 21, 19), ramp, (t >> 4) << 5); top = cb; }
					if (was) break;
				}
			}
			if (need && (top >= bot || solid)) done = 1; c = m;
		}
		while (ln) { ln--; if (u->used < K_SN) u->l[u->used] = u->l[K_SN - 32 + ln]; u->used = (u->used + 1) & 2047; u->clocks += 4; }
		n = u->used; ax = k_sx(ax + e->sx, 24); az = k_sx(az + e->sz, 24);
		if (!(x & 1) && u->twin) second = 1; else if (x & 1 && n > 4 * x + 120) u->twin = u->crowd = 1;
	}
}
static int k_div18(uint32_t n, uint32_t d) { uint32_t q = n / d; return q > 131071 ? 131071 : (int)q; }
static void k_line(kunit *u, const keye *e, int y, uint16_t *sh, uint8_t *dep) {
	static const uint8_t bay[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; static const int8_t dl[4] = {-10, -4, 0, 4};
	int dy = k_sx(2 * y + 1 - 2 * e->y0, 11), ady = (dy < 0 ? -dy : dy) & 1023, kr = k_div18((uint32_t)e->k << 8, ady), vs = k_sx((uint32_t)((int64_t)-dy * e->kinv >> 3), 18), x, dx = e->dx0, dz = e->dz0;
	for (x = 0; x < 256; x++) {
		uint64_t s; int face, s16, s32, data, z, zd, zz, px, pz, hv, j, lx, lz, tu, tv, d, lv, water; int64_t p0;
		while (y >= (int)(u->l[K_AT(u->start[x])] >> 24 & 255) && (u->l[K_AT(u->start[x])] >> 24 & 255) != 240 && u->start[x] < 2047) u->start[x]++;
		s = u->l[K_AT(u->start[x])]; face = s >> 33 & 1; s32 = s >> 32 & 1; data = (int)(s & 0x1FFFF); s16 = k_sx(data, 17);
		p0 = face ? (int64_t)(data >> 5) * vs : (int64_t)(dy < 0 ? s16 : -s16) * kr; z = face ? data >> 5 << 4 : p0 < 0 ? 0 : p0 >> 17 ? 0xFFFF : (int)(p0 >> 1); zd = face ? (z - 100) & 0xFFFF : z; zz = z;
		px = e->ex + k_sx((uint32_t)((int64_t)k_sx(dx >> 6, 18) * zd >> 14), 14); pz = e->ez + k_sx((uint32_t)((int64_t)k_sx(dz >> 6, 18) * zd >> 14), 14); hv = (int)(p0 >> 16) + e->ey;
		j = bay[(y & 3) * 4 + (x & 3)] * 16 - 120; lx = (x ^ y) & 1 ? px + j : px; lz = (x ^ y) & 1 ? pz : pz + j; water = (s >> 21 & 7) == 4;
		tu = face ? (s32 ? px : pz) >> 4 & 31 : ((px >> 4) + (water ? e->drift : 0)) & 31; tv = face ? ~hv & 31 : pz >> 4 & 31;
		if (e->detail == 2 ? zz >= 6144 : 0) { tu &= ~3; tv &= ~3; } else if (e->detail == 1 ? zz >= 4096 : e->detail == 2 && zz >= 2560) { tu &= ~1; tv &= ~1; }
		d = dl[u->tex[(s >> 21 & 7) << 10 | tv << 5 | tu] & 3]; if ((zz >> 10) > 9) d >>= 1;
		lv = 2 * (u->map[(lz >> 8 & 31) << 5 | (lx >> 8 & 31)] >> 5 & 15) + 1 + d + (face ? s32 ? 1 : -2 : 0) - ((zz > e->fog0 ? zz - e->fog0 : 0) * e->fog1 >> 19 & 31); lv = lv < 0 ? 0 : lv > 31 ? 31 : lv;
		sh[x] = (s >> 17 & 15) << 5 | ((s >> 17 & 15) >= 10 ? lv >> 1 : lv); dep[x] = zz >> 8; dx = k_sx(dx + e->sx, 24); dz = k_sx(dz + e->sz, 24);
	}
}
static void k_pics(kunit *u, const uint32_t *w, const keye *e, int y, uint16_t *sh, uint8_t *dep) {
	int n, slot = 0;
	for (n = 0; n < 16 && n < e->count && slot < 8; n++, w += 4) {
		int first = k_sx(w[2] >> 8, 9), last = w[2] & 255, x = k_sx(w[0] >> 8, 10), z = w[0] & 255, du = w[1] & 4095, set = w[1] >> 12 & 15, mir = w[1] >> 16 & 1, at, p, t = 0; const uint8_t *r;
		if (y < first || y > last) continue;
		p = (int)((u->fig ? w[3] & 1023 : (w[3] >> 16 & 3) << 8 | (w[3] & 255)) * (y - first)); at = ((w[3] >> (u->fig ? 11 : 8) & 127) + (p >> 12 & 3)) & 127; r = u->chr + (at << 12 | (p >> 7 & 31) << 5 | ((y - 2) & 7)); slot++;
		for (; t < 4096 && x < 256; t += du, x++) if (x >= 0) { int q = mir ? 31 - (t >> 7) : t >> 7, b = r[(q >> 4 & 1) << 11 | (q >> 1 & 1) << 10 | (q >> 3 & 1) << 4 | (q >> 2 & 1) << 3], v = q & 1 ? b >> 4 : b & 15; if (v && z < dep[x]) { sh[x] = u->colour[set << 4 | v]; dep[x] = z; } }
	}
}
/* the same with pictures stored once as runs (dg_runs.v, mapper 711): the chip needs ten lines to load the first rows, so lines 0 to 9 can lack pictures that begin above */
static void k_runs(kunit *u, const uint32_t *w, const keye *e, int y, uint16_t *sh, uint8_t *dep) {
	int n;
	for (n = 0; n < 16 && n < e->count; n++, w += 4) {
		int first = k_sx(w[2] >> 8, 9), last = w[2] & 255, x = k_sx(w[0] >> 8, 10), z = w[0] & 255, du = w[1] & 511, set = w[1] >> 10 & 15, mir = w[1] >> 17 & 1, pl, v, t = 0, q; uint8_t row[32]; int b, i = 0;
		if (y < first || y > last) continue;
		v = (int)(w[3] & 127) * (y - first) >> 7 & 127; pl = ((w[1] >> 9 & 1) << 12 | (w[2] >> 17 & 1) << 11 | (w[3] >> 7 & 2047)) + (v >> 3); memset(row, 0, 32);
		for (b = 0; b < 8; b++) { q = u->chr[(pl >> 5 & 255) << 11 | (b & 1) << 10 | (pl & 31) << 5 | (b >> 1 & 3) << 3 | (v & 7)]; int l = (q >> 4) + 1; while (l-- && i < 32) row[i++] = q & 15; }
		for (; t < 4096 && (mir ? x >= 0 : x < 256); t += du, x += mir ? -1 : 1) if (x >= 0 && x < 256) { int c = row[t >> 7]; if (c && z < dep[x]) { sh[x] = u->colour[set << 4 | c]; dep[x] = z; } }
	}
}
/* own (713): dots of pictures have shades 448 to 511, {111, 2 bits, colour b, colour a}. On the columns that the program names for each 16 lines (words 80 to 92 of the list,
   from line 1 on: {columns 4, first 5} twice, the left ones lowest) they take no part in the choice of the palette, stay colour 0 in the background and reach the console as patterns
   of its own sprites, a and b as a checkerboard. After milestone M11. */
static uint32_t k_under(const kunit *t, const uint32_t *list, int y, uint8_t *col, int *n) {
	uint32_t w = t->own && y > 0 ? list[80 + ((y - 1) >> 4)] : 0, m = 0; int q, i, c; *n = 0;
	if (!(w >> 5 & 15)) return 0;	/* the chip looks at the second columns only after the first ones */
	for (q = 0; q < 2; q++, w >>= 9) for (c = w & 31, i = w >> 5 & 15; i; i--, c = (c + 1) & 31) { m |= 1u << c; if (col && *n < 8) col[(*n)++] = c; }
	return m;
}
static int k_sprites(const kunit *t, const uint32_t *list, const uint16_t *sh, int y, uint8_t *out) {	/* twice a sprite: low plane, high plane; returns the number of sprites on the line */
	uint8_t col[8]; int n, i, x; k_under(t, list, y, col, &n);
	for (i = 0; i < n; i++) { int lo = 0, hi = 0; for (x = 0; x < 8; x++) { int s = sh[col[i] * 8 + x] & 511, v = s >> 6 == 7 ? ((x + y) & 1 ? s >> 2 : s) & 3 : 0; lo = lo * 2 + (v & 1); hi = hi * 2 + (v >> 1); } *out++ = lo; *out++ = hi; }
	return n;
}
static void k_pixels(const kunit *t, const uint32_t *list, const uint16_t *sh, int y, uint8_t *out) {	/* 32 times palette, low plane, high plane */
	static const uint8_t bay[4][4] = { {0,4,1,5}, {6,2,7,3}, {1,5,0,4}, {7,3,6,2} }; int q, p, x, n; uint32_t m = k_under(t, list, y, 0, &n);
	for (q = 0; q < 32; q++) {
		int best = 0, bc = 1 << 30, lo = 0, hi = 0, un = m >> q & 1;
#define K_OFF(x) (un && (sh[q * 8 + (x)] & 511) >> 6 == 7)
		for (p = 0; p < 4; p++) { int c = 0; for (x = 0; x < 8; x++) if (!K_OFF(x)) c += t->pair[t->shade[sh[q * 8 + x] & 511] & 63] >> (8 * p + 4) & 15; if (c < bc) { bc = c; best = p; } }
		for (x = 0; x < 8; x++) { int s = t->shade[sh[q * 8 + x] & 511], v = K_OFF(x) ? 0 : t->pair[s & 63] >> (8 * best) >> (bay[y & 3][x & 3] < (s >> 6) ? 2 : 0) & 3; lo = lo * 2 + (v & 1); hi = hi * 2 + (v >> 1); }
		*out++ = best; *out++ = lo; *out++ = hi;
	}
}
static void k_draw(kunit *u, int b, int lines, uint8_t *out) {
	keye e; int y; uint16_t sh[256]; uint8_t dep[256]; k_eye(u->list[b] + 64, &e); k_cast(u, &e);
	for (y = 0; y < lines; y++) { k_line(u, &e, y, sh, dep); if (y > 1) (u->runs ? k_runs : k_pics)(u, u->list[b], &e, y, sh, dep); k_pixels(u, u->list[b], sh, y, out + y * 96); }
}
