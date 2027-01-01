/* r1model.h: the scaler of NX-SS in whole numbers, line by line.  SPDX-License-Identifier: GPL-2.0-or-later
   Projection comes from the road unit (r1_put); the strips take the road's or the panorama's dot where no object stands.
   A picture: r1_begin, r1_put for every object, r1_line(0..239).
   Times: run D (while line D - 1 is shown) stores what line D - 2 read, names the reads of line D (their A0-A2 = fy) and draws line D.  So what is named in run D can be drawn from line D + 2 on. */
#include <stdint.h>
#include <string.h>
#ifdef PREP
#include <math.h>
#endif
#define NP 128          /* parts a picture */
#define NS 42           /* row places: the first 32 share the 34 reads of a line, the others take what is left over */
#define NM 64           /* parts read from picture memory, a picture */
#ifndef READS
#define READS 34        /* pieces of 16 dots a line */
#endif
typedef struct { int line, clip, s, xs, U, a, set, mir; } part;                     /* what the list of parts holds; the rest stands in the record a */
typedef struct {
	union { const uint8_t *chr; uint64_t chr_place; }; uint16_t ins[2048]; uint64_t rec[512]; uint64_t tab[256];                     /* picture memory; inside pictures {plane 1, plane 0} by {block 7, row 3, half}; records; colour table {zone, set 5, value 2} -> 4 x {value 2, cost 7} */
	part p[NP]; int np, f0; uint8_t slot[NM][8]; uint64_t freeslots; uint32_t row[NS][8]; int load;     /* slot[]: 0 none, 1 refused, 64 + number */
#if NS > 32
	uint16_t q[2][READS + 16]; uint8_t qs[2][READS + 16]; int qn[2], qe[2]; uint32_t st[2][READS + 16]; uint8_t lb[256];             /* line store {shadow, set 5, value 2} */
#else
	uint16_t q[2][READS]; uint8_t qs[2][READS]; int qn[2]; uint32_t st[2][READS]; uint8_t lb[256];             /* line store {shadow, set 5, value 2} */
#endif
	int refused, missed, late; int c_reads[240], c_parts[240], c_dots[240], c_seen[240], c_clk[240], c_act[240], c_wanted[240]; int objs, gone;  /* reports */
} r1;
static int r1_div(int a, int b) { int n = a < 0, q = (n ? -a : a) / b; if (q > 1023) q = 1023; return n ? -q - 1 : q; }             /* a serial divider: magnitude, then sign; one too far to the left is harmless */
#if NS > 32
static void r1_begin(r1 *c, int f0) { c->np = 0; c->f0 = f0; c->freeslots = NS == 64 ? ~0ull : (1ull << NS) - 1; memset(c->slot, 0, sizeof c->slot); c->load = c->refused = c->missed = c->late = 0; c->qn[0] = c->qn[1] = c->qe[0] = c->qe[1] = 0; c->objs = c->gone = 0; }
#else
static void r1_begin(r1 *c, int f0) { c->np = 0; c->f0 = f0; c->freeslots = NS == 64 ? ~0ull : (1ull << NS) - 1; memset(c->slot, 0, sizeof c->slot); c->load = c->refused = c->missed = c->late = 0; c->qn[0] = c->qn[1] = 0; c->objs = c->gone = 0; }
#endif
/* a part's record {set 4, x 6 signed, height above ground / 8: 4, rows / 8 - 1: 5, columns - 1: 3, block 14}; blocks from 16256 on = inside the chip */
#define P_W(q) (((q) >> 14 & 7) + 1)
#define P_H(q) (((q) >> 17 & 31) + 1)
#define P_V(q) ((q) >> 22 & 15)
#define P_IN(q) (((q) & 16383) >= 16256)
/* an object from the road unit, in the order near to far: sx = place of the anchor, line = first line below its feet, clip = first line hidden by a nearer hill, dist in 1/256 m */
static int r1_put(r1 *c, int sx, int line, int clip, int dist, int a, int variant, int mir) {
	int s, n, i, some = 0; uint64_t r;
#ifdef PREP      /* only for the comparison with a chip that cannot scale: every object is shown in the nearest of a library of ready sizes, PREP percent apart */
	{ double q = log(1 + PREP / 100.); dist = (int)(exp(q * floor(log(dist) / q + .5)) + .5); }
#endif
	if (clip > 240) clip = 240; if (clip < 0) clip = 0;
	for (;;) { r = c->rec[a & 511]; s = (int)((uint64_t)dist * (r & 2047) >> 10); n = (r >> 11 & 7) + 1; if (s <= 1024 || r >> 14 & 1) break; a = (int)(r >> 21 & 511); }        /* size record {record of the next smaller size 9, set 5, 0, last, parts - 1: 3, K 11} */
	if (s >= 4096 || s < 16) { c->gone++; return 0; }
	for (i = 1; i <= n; i++) { uint64_t q = c->rec[(a + i) & 511]; part *p = c->p + c->np; int u0 = (int)(q >> 26 & 63), uL, x0, xs, U, w = P_W(q);
		if (c->np == NP) break; if (u0 > 31) u0 -= 64;
		uL = mir ? -(u0 + 4 * w) : u0; x0 = sx + r1_div(uL * 4096, s); xs = x0 < 0 ? 0 : x0; if (xs > 255) continue; U = (xs - sx) * s + (s >> 1) - uL * 4096; while (U < 0) { U += s; xs++; } if (U >= w << 14 || xs > 255) continue;
		p->line = line; p->clip = clip; p->s = s; p->xs = xs; p->U = U; p->mir = mir; p->a = (a + i) & 511; p->set = (int)((q >> 32 & 15) == 15 ? 31 : ((q >> 32 & 15) + (r >> 16 & 31) + (q >> 32 & 15 ? 0 : variant)) & 31); c->np++; some = 1; }
	c->objs += some; return some;
}
static void r1_line(r1 *c, int d) {          /* run D: d = 0 to 239 in order; afterwards c->lb is the line */
#if NS > 32
	int i, j, n, m = 0, fy = (c->f0 + d) & 7, scan = 4, draw, rd = 0, ne = 0; uint16_t *q = c->q[d & 1]; uint8_t *qs = c->qs[d & 1];
#else
	int i, j, n, m = 0, fy = (c->f0 + d) & 7, scan = 4, draw, rd = 0; uint16_t *q = c->q[d & 1]; uint8_t *qs = c->qs[d & 1];
#endif
	for (i = 0; i < c->qn[d & 1]; i++) c->row[qs[i]][(c->f0 + d - 2) & 7] = c->st[d & 1][i];
#if NS > 32
	for (i = 0; i < c->qe[d & 1]; i++) { int got = 33 - i >= c->qn[d & 1]; if (!got) c->missed++; c->row[qs[READS + i]][(c->f0 + d - 2) & 7] = got ? c->st[d & 1][READS + i] : 0; }
	scan += 2 * (c->qn[d & 1] + c->qe[d & 1]); draw = scan; memset(c->lb, 0, 256); c->c_wanted[d] = c->c_parts[d] = c->c_dots[d] = c->c_seen[d] = c->c_act[d] = 0;
#else
	scan += c->qn[d & 1]; draw = scan; memset(c->lb, 0, 256); c->c_wanted[d] = c->c_parts[d] = c->c_dots[d] = c->c_seen[d] = c->c_act[d] = 0;
#endif
	/* one pass over the parts, near to far: name what the console's pauses of line d shall fetch, and draw line d */
	for (n = 0; n < c->np; n++) { part *p = c->p + n; uint64_t rec = c->rec[p->a]; int w = P_W(rec), hh = P_H(rec) * 8, lo = P_V(rec) * 8, in = P_IN(rec), g = p->line - 1 - d, now = (g * p->s + (p->s >> 1)) >> 10, up2 = ((g - 2) * p->s + (p->s >> 1)) >> 10, up6 = ((g + 6) * p->s + (p->s >> 1)) >> 10;      /* rows counted from the ground; >> rounds down, so below the ground they are negative */
		int j0 = p->U >> 14, end = p->U + (256 - p->xs) * p->s, j1, over = now < lo || d >= p->clip, vis = !over && now < lo + hh, sl[8], mm = m; j1 = end > w << 14 ? w : (end + 16383) >> 14; if (!in) m++;
		scan += 4;
		if (!in && mm >= NM) { if (d == 0) c->refused++; continue; }
		if (!in) { int r = up2 - ((up2 + fy + 1) & 7), top = lo + hh - 1 - r, fetch = r >= lo && r < lo + hh && d + 2 < p->clip && !(d >= 8 && up6 - r < 8);        /* the next row that the console's three address bits allow: rows are stored from the top, so row mod 8 = 7 - up mod 8.  Last term: read eight lines ago */
#if NS > 32
			if (over) { if (c->slot[mm][j0]) for (j = j0; j < j1; j++) { int v = c->slot[mm][j]; scan++; if (v & 64) { c->freeslots |= 1ull << (v & 63); if ((v & 63) < 32) c->load -= p->s; } c->slot[mm][j] = 0; } continue; }
#else
			if (over) { if (c->slot[mm][j0]) for (j = j0; j < j1; j++) { int v = c->slot[mm][j]; scan++; if (v & 64) { c->freeslots |= 1ull << (v & 63); c->load -= p->s; } c->slot[mm][j] = 0; } continue; }
#endif
			if (r < lo + hh) for (j = j0; j < j1; j++) { int v = c->slot[mm][j]; scan += 2;
#if NS > 32
				if (!v && r >= lo) { uint64_t lo32 = c->load + p->s <= READS * 1024 ? c->freeslots & 0xffffffffu : 0, fr = lo32 ? lo32 : c->freeslots >> 32 << 32; if (!fr) { v = 1; c->refused++; } else { for (i = 0; !(fr >> i & 1); i++); c->freeslots &= ~(1ull << i); v = 64 | i; if (i < 32) c->load += p->s; } c->slot[mm][j] = v; }
				if (v & 64) c->c_act[d]++; if (!(v & 64) || !fetch) continue; c->c_wanted[d]++; i = (v & 63) < 32 ? rd++ : READS + ne++; q[i] = (rec + (top >> 3) * w + (p->mir ? w - 1 - j : j)) & 16383; qs[i] = v & 63; }
#else
				if (!v && r >= lo) { if (!c->freeslots || c->load + p->s > READS * 1024) { v = 1; c->refused++; } else { for (i = 0; !(c->freeslots >> i & 1); i++); c->freeslots &= ~(1ull << i); v = 64 | i; c->load += p->s; } c->slot[mm][j] = v; }
				if (v & 64) c->c_act[d]++; if (!(v & 64) || !fetch) continue; c->c_wanted[d]++; if (rd >= READS) { c->missed++; continue; }
				q[rd] = (rec + (top >> 3) * w + (p->mir ? w - 1 - j : j)) & 16383; qs[rd++] = v & 63; }
#endif
			for (j = j0; j < j1; j++) sl[j] = c->slot[mm][j]; if (d < 10) vis = 0; }
		if (!vis) continue;
		{ int top = lo + hh - 1 - now, x, U; if (draw < scan) draw = scan; if (draw > 3100) { c->late++; continue; } c->c_parts[d]++; draw += 3;
		for (x = p->xs, U = p->U; x < 256 && U < w << 14; x++, U += p->s) { int u = U >> 10, k, v, b; uint32_t R; draw++; c->c_dots[d]++; j = u >> 4; k = p->mir ? w - 1 - j : j; if (p->mir) u ^= 15; 
			if (in) { int a = (((int)(rec & 127) + (top >> 3) * w + k) & 127) << 4 | (top & 7) << 1; R = c->ins[a] << 16 | c->ins[a | 1]; } else { if (!(sl[j] & 64)) continue; R = c->row[sl[j] & 63][top & 7]; }      /* {left half {plane 1, plane 0}, right half} */
			b = 7 - (u & 7); i = u & 8 ? R & 65535 : R >> 16; v = (i >> (8 + b) & 1) << 1 | (i >> b & 1);
			if (!v || c->lb[x] & 3) continue; if (p->set == 31) { c->lb[x] |= 128; continue; } c->lb[x] = (c->lb[x] & 128) | p->set << 2 | v; c->c_seen[d]++; } } }
#if NS > 32
	c->qn[d & 1] = rd; c->qe[d & 1] = ne; c->c_reads[d] = rd + ne; c->c_clk[d] = draw > scan ? draw : scan;
#else
	c->qn[d & 1] = rd; c->c_reads[d] = rd; c->c_clk[d] = draw > scan ? draw : scan;
#endif
	/* the reads of line d */
#if NS > 32
	for (i = 0; i < READS + ne; i++) { uint32_t w[2]; if (i == rd && i < READS) i = READS; if (i >= READS + ne) break; int k; for (k = 0; k < 2; k++) { int A = (q[i] >> 6) << 11 | (q[i] & 63) << 4 | fy; w[k] = c->chr[A | k << 10] | c->chr[A | k << 10 | 8] << 8; } c->st[d & 1][i] = w[0] << 16 | w[1]; }
#else
	for (i = 0; i < rd; i++) { uint32_t w[2]; int k; for (k = 0; k < 2; k++) { int A = (q[i] >> 6) << 11 | (q[i] & 63) << 4 | fy; w[k] = c->chr[A | k << 10] | c->chr[A | k << 10 | 8] << 8; } c->st[d & 1][i] = w[0] << 16 | w[1]; }
#endif
}
/* one strip of 8 dots: colours col[8] = {set 5, value 2}, zone; answers palette << 16 | plane 1 << 8 | plane 0 */
static int r1_strip(const r1 *c, const uint8_t *col, int zone) {
	int i, j, best = 0, cost[4] = {0}, lo[4] = {0}, hi[4] = {0}; for (i = 0; i < 8; i++) { uint64_t T = c->tab[zone << 7 | (col[i] & 127)]; for (j = 0; j < 4; j++) { int b = T >> (9 * j + 7) & 3; cost[j] += T >> 9 * j & 127; lo[j] = lo[j] << 1 | (b & 1); hi[j] = hi[j] << 1 | b >> 1; } }
	for (j = 1; j < 4; j++) if (cost[j] < cost[best]) best = j; return best << 16 | hi[best] << 8 | lo[best]; }
