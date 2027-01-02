/* A piece of one line of a polygon, eight dots at a time: what the loop over the dots in u_draw() did one by one.  The largest of {order, shade} stays, whatever came first.
   xa = the line's first dot of the block, a multiple of 8; [x0, x1) = the dots that belong to the polygon.  GPL-2.0-or-later */
typedef int16_t pr_v __attribute__((vector_size(16)));
#define PR_ALL(x) ((pr_v){0} + (int16_t)(x))
static inline pr_v pr_get(const uint16_t *p) { pr_v v; memcpy(&v, p, 16); return v; }
static inline void pr_block(uint16_t *sh, uint16_t *pr, pr_v P, int xa, int x0, int x1, pr_v light, int f, int base, int odd) {
	static const pr_v seven = {0, 1, 2, 3, 4, 5, 6, 7}; pr_v X = seven + PR_ALL(xa), in = (X >= PR_ALL(x0)) & (X < PR_ALL(x1)), V = light >> 9, o = pr_get(pr + xa), s = pr_get(sh + xa), most = PR_ALL(31), up, over;
	if (odd >= 0) in &= (X & 1) == PR_ALL(odd); V &= V > 0; over = V > most; V = (most & over) | (V & ~over); V = (V >> f) + PR_ALL(base);
	in &= P >= o; up = in & ((P > o) | (V > s)); s = (V & up) | (s & ~up); o = (P & in) | (o & ~in); memcpy(sh + xa, &s, 16); memcpy(pr + xa, &o, 16);
}
/* lb = light at dot 0 in 1/512 steps (only its low 16 bits count), gx = light a dot */
#define PR_LIGHT(lb, gx, xa) (PR_ALL((lb) + (gx) * (xa)) + PR_ALL(gx) * (pr_v){0, 1, 2, 3, 4, 5, 6, 7})
static inline void pr_flat(uint16_t *sh, uint16_t *pr, int prio, int x0, int x1, int lb, int gx, int f, int base, int odd) {
	int xa = x0 & ~7; pr_v L = PR_LIGHT(lb, gx, xa), d = PR_ALL(8 * gx), P = PR_ALL(prio); for (; xa < x1; xa += 8, L += d) pr_block(sh, pr, P, xa, x0, x1, L, f, base, odd);
}
/* depth: worked out every 4 dots and halved between, zz = 1/z at the 4 dots that hold x0, dz = its step to the next 4 */
static inline void pr_deep(uint16_t *sh, uint16_t *pr, int64_t zz, int64_t dz, int x0, int x1, int lb, int gx, int f, int base, int odd) {
	int xa = x0 & ~7, a, b, c, d; pr_v L = PR_LIGHT(lb, gx, xa), s = PR_ALL(8 * gx); if (x0 & 4) zz -= dz; a = u_float(zz);
	for (; xa < x1; xa += 8, L += s) { b = u_float(zz += dz); c = u_float(zz += dz); d = b - a; { int e = c - b; pr_v P = {a, a + (d >> 2), a + (d >> 1), a + (d >> 2) + (d >> 1), b, b + (e >> 2), b + (e >> 1), b + (e >> 2) + (e >> 1)}; pr_block(sh, pr, P, xa, x0, x1, L, f, base, odd); } a = c; }
}
