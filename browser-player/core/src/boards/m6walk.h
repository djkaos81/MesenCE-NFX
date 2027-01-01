/* The polygon unit of mapper 706 in whole numbers: what pl_xclip.v, pl_line.v and pl_pixel.v do, after nesproc/hw/fixed.py, with clipping.
   GPL-2.0-or-later */
#include <stdint.h>
#include <string.h>
typedef struct { int v[4][3], light[4], base, prio, cull, nofog, dots; } upoly;
typedef struct { int x[4], y[4], base, lev, gx, gy, prio, dots; } urec;
typedef struct { uint16_t shade[512]; uint32_t pair[64]; int f1, plain; int32_t r[32]; int form; } utab;	/* form: 1 = every run has a matrix, 2 = finer light slopes and dots (mapper 731), 4 with 2 = slopes as coarse as in M6 */
static int u_fine = 0;	/* r = registers 32-59 */
static int u_clamp(int64_t v, int m) { return v < -m ? -m : v > m ? m : (int)v; }
static int64_t u_div(int64_t a, int64_t b) { int64_t q = (a < 0 ? -a : a) / b; return a < 0 ? -q : q; }
#define U_REC 9
/* one record from four corners in camera coordinates: 0 = not visible */
static int u_shape(int64_t c[4][3], const int *l, const upoly *p, urec *o) {
	int i, a, top, o1 = 0, o2 = 0, o3 = 0, o4 = 0, x[4], y[4], L[4]; int64_t area, h1, h2, d;
	for (i = 0; i < 4; i++) {
		x[i] = 512 + u_clamp(u_div(c[i][0] * 512, c[i][2]), 8191); y[i] = 480 - u_clamp(u_div(c[i][1] * 512, c[i][2]), 8191);
		o1 += x[i] <= 0; o2 += x[i] >= 1024; o3 += y[i] <= 2; o4 += y[i] >= 960;
	}
	if (o1 == 4 || o2 == 4 || o3 == 4 || o4 == 4) return 0;
	for (top = 0, i = 1; i < 4; i++) if (y[i] < y[top]) top = i;
	for (i = 0; i < 4; i++) { o->x[i] = x[(top + i) & 3]; o->y[i] = y[(top + i) & 3]; L[i] = l[(top + i) & 3]; }
#define DX(i) (int64_t)(o->x[i] - o->x[0])
#define DY(i) (int64_t)(o->y[i] - o->y[0])
	h1 = DX(1) * DY(2) - DX(2) * DY(1); h2 = DX(2) * DY(3) - DX(3) * DY(2); area = h1 + h2; if (area < 0 && p->cull) return 0;
	a = area < 0 ? (h2 - h1 < 0) : (h1 - h2 < 0); a++; d = DX(a) * DY(a + 1) - DX(a + 1) * DY(a); o->gx = o->gy = 0;
	{	/* an area of nothing: the divider answers with its largest number */
		int64_t A = L[a] - L[0], B = L[a + 1] - L[0], s = d < 0 ? -1 : 1, D = d * s, gx, gy; gx = s * (A * DY(a + 1) - B * DY(a)) * 64; gy = s * (B * DX(a) - A * DX(a + 1)) * 64;
		o->gx = 2 * (D ? u_clamp(u_div(gx, D), 127) : gx < 0 ? -127 : 127); o->gy = 2 * (D ? u_clamp(u_div(gy, D), 127) : gy < 0 ? -127 : 127);
	}
	if (u_fine) {	/* 1/512 light step a dot; large ones without the last two bits */
		int64_t A = L[a] - L[0], B = L[a + 1] - L[0], s = d < 0 ? -1 : 1, D = d * s, gx = s * (A * DY(a + 1) - B * DY(a)) * 256, gy = s * (B * DX(a) - A * DX(a + 1)) * 256;
		o->gx = D ? u_clamp(u_div(gx, D), 511) : gx < 0 ? -511 : 511; o->gy = D ? u_clamp(u_div(gy, D), 511) : gy < 0 ? -511 : 511;
		if (u_fine > 1 || o->gx > 127 || o->gx < -127) o->gx = o->gx >> 2 << 2; if (u_fine > 1 || o->gy > 127 || o->gy < -128) o->gy = o->gy >> 2 << 2; if (p->dots) o->gx = 0;
	}
	o->dots = p->dots; o->lev = L[0]; o->base = p->base; o->prio = p->prio; return 1;
}
/* the matrix of a run (3 x 4 numbers, the last column its place) and the camera in the same form (last column: the eye): place and matrix in front of the camera */
static void u_mix(const int32_t *run, const int32_t *cam, int32_t *w) {
	int p, i, k; int64_t d[3], a;
	for (p = 0; p < 3; p++) { d[p] = run[4 * p + 3] - cam[4 * p + 3]; d[p] = ((d[p] & 0x3FFFF) ^ 0x20000) - 0x20000; }
	for (p = 0; p < 3; p++) for (i = 0; i < 4; i++) {
		for (a = 0, k = 0; k < 3; k++) a += (int64_t)cam[4 * p + k] * (i == 3 ? d[k] : run[4 * k + i]);
		a >>= 14; a = a < -131072 ? -131072 : a > 131071 ? 131071 : a; w[i == 3 ? p : 3 + 3 * p + i] = (int32_t)a;
	}
}
/* fog, five planes, one record for each two corners after the first. Returns the number of records, -1 = too many corners */
static int u_transform(const utab *t, const upoly *p, urec *o, int *cuts) {
	u_fine = t->form >> 1 & 3;
	static const int64_t pl[5][4] = { {16384, 0, 0, 122}, {12288, -2048, 0, 0}, {12288, 2048, 0, 0}, {6144, 0, -2048, 0}, {6144, 0, 2048, 0} };
	int64_t q[16][4], s[16][4], D[16]; int i, j, k, m, n = 4, u, side[5] = {0}, any = 0, rec = 0; const int32_t *E = t->r, *M = t->r + 3; int64_t sub = t->r[14], near_ = t->r[21];
	for (i = 0; i < 4; i++) {
		int64_t e[3], z;
		for (k = 0; k < 3; k++) e[k] = p->v[i][k] * sub - (t->form & 1 ? 0 : E[k]);
		for (k = 0; k < 3; k++) q[i][k] = (M[3 * k] * e[0] + M[3 * k + 1] * e[1] + M[3 * k + 2] * e[2] + (t->form & 1 ? (int64_t)E[k] << 14 : 0)) >> 14,	/* form 1 (mapper 731): E is the place of the run in front of the camera */
			 q[i][k] = q[i][k] < -131072 ? -131072 : q[i][k] > 131071 ? 131071 : q[i][k];
		z = q[i][2]; q[i][3] = p->light[i]; if (!p->nofog && z >= t->r[12]) { q[i][3] -= ((z - t->r[12]) * t->r[13]) >> 16; if (q[i][3] < 0) q[i][3] = 0; }
		side[0] += z < near_; side[1] += q[i][0] > z; side[2] += q[i][0] < -z; side[3] += q[i][1] * 16 > z * 15; side[4] += q[i][1] * 16 < -z * 15;
	}
	*cuts = 0; for (i = 0; i < 5; i++) { if (side[i] == 4) return 0; any |= side[i]; }
	for (m = 0; any && m < 5; m++) {
		int neg = 0; if (!side[m]) continue;
		for (i = 0; i < n; i++) { D[i] = (q[i][2] * pl[m][0] + q[i][0] * pl[m][1] + q[i][1] * pl[m][2] - pl[m][3] * 16384) >> 14; neg |= D[i] < 0; }
		if (!neg) continue;
		++*cuts;
		for (u = i = 0; i < n; i++) {
			j = i + 1 == n ? 0 : i + 1; if (D[i] >= 0) { memcpy(s[u], q[i], sizeof s[u]); u++; }
			if ((D[i] < 0) != (D[j] < 0)) { int a = D[i] < 0 ? j : i, b = i + j - a; int64_t f = D[a] * 16384 / (D[a] - D[b]); for (k = 0; k < 4; k++) s[u][k] = (f * q[b][k] - f * q[a][k] + 16384 * q[a][k]) >> 14; u++; }
			if (n + u > 15) return -1;
		}
		if (!u) return 0;
		n = u; memcpy(q, s, sizeof q);
	}
	for (k = 1;;) {
		int l[4], v[4]; int64_t c[4][3]; v[0] = 0; v[1] = k; v[2] = k + 1 < n ? k + 1 : k; v[3] = v[2] + 1 < n ? v[2] + 1 : v[2];
		for (i = 0; i < 4; i++) { for (j = 0; j < 3; j++) c[i][j] = q[v[i]][j]; l[i] = (int)q[v[i]][3]; }
		rec += u_shape(c, l, p, o + rec); k = v[3]; if (k == n - 1) return rec;
	}
}
static int u_edge(const urec *r, int c, int e, int m, int *x, int *s, int *last) {
	while (m < 4) {
		int i = e ? (4 - m) & 3 : m, j = e ? 3 - m : (m + 1) & 3; m++;
		if (r->y[j] > c) { *s = u_clamp(u_div((int64_t)(r->x[j] - r->x[i]) * 512, r->y[j] - r->y[i]), 131071); *x = r->x[i] * 128 + (int)(((int64_t)*s * (c - r->y[i])) >> 2); *last = (r->y[j] - 3) >> 2; return m; }
	}
	return -1;
}
/* strips: attribute, low plane, high plane of 240 lines x 32 */
static uint16_t u_sh[240][256];      /* the number of every dot, 9 bits */
static void u_draw(const utab *t, const urec *r, int n) {
	static uint16_t pr[240][256]; uint16_t (*sh)[256] = u_sh; int i, y, x;
	memset(u_sh, 0, sizeof u_sh); memset(pr, 0, sizeof pr);
	for (i = 0; i < n; i++, r++) {
		int k[2] = {0, 0}, ex[2], es[2], el[2] = {-1, -1}, lb = 0, first = 1, f = r->base >= t->plain ? 5 : r->base >= t->f1 ? 1 : 0;
		for (y = 0; y < 240; y++) {
			int c = 4 * y + 2, e, l, h, x0, x1; if (r->y[0] > c) continue;
			if (first) { first = 0; lb = r->lev * (t->form & 2 ? 64 : 32) + ((r->gy * (c - r->y[0]) - r->gx * r->x[0]) >> 2); }
			for (e = 0; e < 2; e++) if (el[e] < y) if ((k[e] = u_edge(r, c, e, k[e], &ex[e], &es[e], &el[e])) < 0) goto done;
			l = ex[0] < ex[1] ? ex[0] : ex[1]; h = ex[0] < ex[1] ? ex[1] : ex[0]; x0 = (l + 255) >> 9; x1 = (h + 255) >> 9; if (x0 < 0) x0 = 0; if (x1 > 256) x1 = 256;
			for (x = x0; x < x1; x++) if (r->prio >= pr[y][x] && !(r->dots && (x + y & 1))) { int v = t->form & 2 ? (int16_t)(lb + r->gx * x) >> 9 : (lb + r->gx * x) >> 8; pr[y][x] = r->prio; v = v < 0 ? 0 : v > 31 ? 31 : v; sh[y][x] = r->base + (v >> f); }
			ex[0] += es[0]; ex[1] += es[1]; lb += r->gy;
		}
	done:;
	}
}
/* the colours of tile q in line y, with the tables as they are now: palette, two bit planes */
static void u_cell(const utab *t, int y, int q, uint8_t *out) {
	static const uint8_t bay[4][4] = { {0,4,1,5}, {6,2,7,3}, {1,5,0,4}, {7,3,6,2} }; const uint16_t *sh = u_sh[y] + q * 8; int p, x, best = 0, bc = 1 << 30, lo = 0, hi = 0;
	for (p = 0; p < 4; p++) { int c = 0; for (x = 0; x < 8; x++) c += t->pair[t->shade[sh[x] & 511] & 63] >> (8 * p + 4) & 15; if (c < bc) { bc = c; best = p; } }
	for (x = 0; x < 8; x++) { int s = t->shade[sh[x] & 511], v = t->pair[s & 63] >> (8 * best) >> (bay[y & 3][x & 3] < (s >> 6) ? 2 : 0) & 3; lo = lo * 2 + (v & 1); hi = hi * 2 + (v >> 1); }
	out[0] = best; out[1] = lo; out[2] = hi;
}
/* polygon n of a scene from picture memory (layout: mapper_m6_live.v) */
static void u_fetch(const uint8_t *m, int n, upoly *p) {
	uint8_t b[32]; int i, k;
	for (i = 0; i < 32; i++) b[i] = m[(n >> 6) << 11 | (i & 1) << 10 | (n >> 3 & 7) << 7 | (i >> 2) << 4 | (i >> 1 & 1) << 3 | (n & 7)];
	for (i = 0; i < 4; i++) { for (k = 0; k < 3; k++) p->v[i][k] = (int16_t)(b[8 * i + 2 * k] | b[8 * i + 2 * k + 1] << 8); p->light[i] = b[8 * i + 6]; }
	p->base = b[7] | (b[15] & 1) << 8; p->nofog = b[15] >> 1 & 1; p->cull = b[15] >> 2 & 1; p->dots = b[15] >> 3 & 1; p->prio = b[23] | (b[31] & 1) << 8;
}
