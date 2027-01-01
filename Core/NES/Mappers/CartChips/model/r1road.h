/* r1road.h: reference model of the R1 road unit (NX-SS). Whole numbers only, the same steps as the unit's program (hdl/road.r1a).   GPL-3.0-or-later   version 3
   Use:  r1_walk(&r, cells, ncells, &cam, objs, nobj, out)   once a picture; projects the objects, near to far, and stores the visible edges of the road
         r1_line(&r, y, dots)                                  for every line from 0 to 239, in this order: 256 shades of 5 bits {set 3, value 2}; returns 1 if the line belongs to the road
   Units: along the course, sideways, height 1/256 m; screen 1/8 dot, 1/8 line. Lens 168 dots across, 192 lines down for 1 m at 1 m.
   Cell (16 m, 8 bytes): curve s8 1/8192 per m; slope s8 1/256; kind u8 (0-2 ground left, 3-5 right, 6 tunnel, 7 event: 6 and 7 are not used here); look u8 = 512 / lanes - 1 (2 lanes 255, 3: 170, 4: 127);
     width u8 half the asphalt; gap u8 half the distance of the middles of two roads, 0 = one road; shl, shr u8 from the asphalt to the second ground, left and right; these four in 1/8 m.
     Values hold at the start of the cell and run in a straight line to the next (kind and look: whole cell).
   Kerb stones, dashes and ground bands: 8 m and 8 m. The unit sees 448 m. */
#ifndef R1ROAD_H
#define R1ROAD_H
#include <stdint.h>
#include <string.h>
#define R1_F 11010048               /* 168 << 16 */
#define R1_NEAR 128                 /* half a metre */
#define R1_STEPS 224                /* of 2 m */
#define R1_EDGES 128
typedef struct { int8_t curve, slope; uint8_t kind, look, width, gap, shl, shr; } r1_cell;
typedef struct { int32_t s, side, high, hor, yaw, water; } r1_cam;   /* place, x from the middle, height above the road (614 = 2.4 m), line of the flat horizon in 1/8, turn to the left in 1/2048 dot m a step (1 degree = 12000), travel of the water 0..4095 */
typedef struct { int32_t s, x, h; } r1_obj;                           /* absolute place, x from the middle, height of the anchor above the ground in 1/16 m */
typedef struct { int32_t sx, line, clip, dist, scale, id; } r1_out;    /* anchor in 1/8 dot and 1/8 line; first line hidden by nearer ground (draw lines < clip only); distance 1/256 m; scale 1/256 dot a metre */
typedef struct { int k, y, x, start; } r1_edge;                       /* 8 + 12 + 15 + 1 bits */
typedef struct { union { const r1_cell *c; uint64_t c_place; }; int nc, s, part, hor, water, n, cur, end, top, over, maxe; int64_t mP, mQ, mD; r1_edge e[R1_EDGES + 2]; } r1_road;
static int r1_mul(int64_t a, int64_t b) { return (int)(a * b >> 12); }
static int r1_div(int64_t n, int d) { if (n < 0) return 0; if (d <= 0) return 32767; n /= d; return n > 32767 ? 32767 : (int)n; }
static const r1_cell *r1_at(const r1_road *r, int i) { return &r->c[(unsigned)i % (unsigned)r->nc]; }
#define R1_VAL(v, u) (16 * a->v + r1_mul(16 * (b->v - a->v), u))        /* a cell value between two cells, 1/16 */
static int r1_walk(r1_road *r, const r1_cell *c, int nc, const r1_cam *v, const r1_obj *ob, int nob, r1_out *out) {
    int step = v->s >> 9, part = 512 - (v->s & 511), po = 0, no = 0, top = 240, have = 1024, last = 0, z = part, PD = 0, X, Y;
    int64_t P = -(int64_t)v->side * 1344, Q = (int64_t)v->high * 1536, D = v->yaw; r->c = c; r->nc = nc; r->s = v->s; r->part = part; r->hor = v->hor; r->water = v->water; r->n = 0; r->over = 0; r->mP = r->mQ = r->mD = 0;
    for (int k = 0; k < R1_STEPS; k++, step++, z += 512) {
        const r1_cell *a = r1_at(r, step >> 3), *b = r1_at(r, (step >> 3) + 1); int jj = 512 * (step & 7) + 256, dd = r1_mul(R1_VAL(curve, jj), 43008), g = r1_mul(R1_VAL(slope, jj), 49152);
        if (!k) { int t = r1_mul(dd, 8 * part); Q -= r1_mul(g, 128 * part); P += r1_mul(r1_mul(t, 2048) + D, 8 * part); D += t; PD = g = 0; }
        else { Q -= 16 * g; PD = r1_mul(dd, 2048) + D; P += PD; D += dd; }
        for (; po < nob && ob[po].s - v->s < z; po++) {
            int zo = ob[po].s - v->s; if (zo < R1_NEAR) continue;
            int u = 128 * (z - zo); r1_out *o = out + no++; o->id = po; o->dist = zo; o->clip = top; o->scale = R1_F / zo;
            o->sx = r1_div(P - r1_mul(PD >> 4, u) + ob[po].x * 1344 + (int64_t)zo * 16384, zo) - 15360;
            o->line = r1_div(Q + r1_mul(g, u) + (int64_t)zo * 2048, zo) + v->hor - 2048 - r1_mul(o->scale, 8 * ob[po].h);
        }
#define R1_MAX(m, q) { int64_t w = (q) < 0 ? -(q) : (q); if (w > r->m) r->m = w; }
        R1_MAX(mP, P) R1_MAX(mQ, Q) R1_MAX(mD, D)
        if (z < R1_NEAR) continue;
        X = r1_div(P + (int64_t)z * 16384, z) - 15360; Y = r1_div(Q + (int64_t)z * 2048, z) + v->hor - 2048; if (Y < 0) Y = 0; if (Y > 4095) Y = 4095;
        int first = r1_mul(Y + 3, 512), show = first - top + have < 0;                 /* first line whose middle lies below the edge */
        if (show) { r->n += 1 - last; last = 1; top = first; } else { last = 0; have = 0; }  /* an edge that shows nothing waits at the end of the list, in case the next piece shows */
        if (r->n > R1_EDGES - 2) { r->over = 1; r->n = R1_EDGES - 2; }
        r->e[r->n] = (r1_edge){k, Y, X >> 1, !show}; if (show) r->n++;
    }
    r->cur = r->end = r->n - 1; r->top = top; if (r->n > r->maxe) r->maxe = r->n; return no;
}
/* ---- one line ---- */
#ifndef R1_CALM
#define R1_CALM 420
#endif
typedef struct { int x, m, hw, gap, sl, sr, cov, wat, kind, look, z0, dz, high; } r1_row;       /* 1/8 dot; coverage 0..16 */
static int r1_tri(int v) { return v & 2048 ? ~v & 2047 : v & 2047; }
static int r1_cover(int z, int dz, int off) { /* z = nearest place of the line */ return dz + r1_mul(z, 56) >= R1_CALM ? 8 : r1_div(8 * (r1_tri(z + dz + off) - r1_tri(z + off) + dz), dz); }    /* share of the light half in what a line shows; if that is much, or far away on a slope that faces us, the mean, so that nothing blinks */
static int r1_row_at(r1_road *r, int y, r1_row *q) {
    int yc = 8 * y + 4, lim = 8 * r->top < r->hor ? 8 * r->top : r->hor; if (yc < lim || r->n < 2) { r->cur = r->end; return 0; }       /* above the road: start again, so that a picture can be shown twice */
    for (int i = r->cur;;) { int j = i - 1; if (r->e[j].start) j--; if (j >= 1 && r->e[j].y <= yc) i = j; else { r->cur = i; break; } }
    const r1_edge *A = &r->e[r->cur - 1], *B = &r->e[r->cur]; int ma = R1_F / (r->part + 512 * A->k), mb = R1_F / (r->part + 512 * B->k), d = A->y - B->y, t = A->y - yc; if (t < 0) t = 0; if (t > d) t = d;
    int f = r1_div(t << 12, d), e = r1_div(16384, d), m = q->m = ma + r1_mul(mb - ma, f), dm = -r1_mul(mb - ma, e), lo = m - dm < 90 ? 90 : m - dm;
    q->x = 2 * A->x + r1_mul(2 * (B->x - A->x), f); q->z0 = R1_F / (m + dm < 1 ? 1 : m + dm); q->dz = R1_F / lo - q->z0; if (q->dz < 1) q->dz = 1;
    int at = r->s + R1_F / (m < 1 ? 1 : m), u = at & 4095; const r1_cell *a = r1_at(r, at >> 12), *b = r1_at(r, (at >> 12) + 1);
    q->hw = r1_mul(R1_VAL(width, u), m); q->gap = r1_mul(R1_VAL(gap, u), m); q->sl = r1_mul(R1_VAL(shl, u), m); q->sr = r1_mul(R1_VAL(shr, u), m); q->kind = a->kind; q->look = a->look; q->high = yc < r->hor;
    q->cov = r1_cover(q->z0, q->dz, r->s & 0x1FFFF); q->wat = r1_cover(q->z0, q->dz, (r->s & 0x1FFFF) + r->water); return 1;
}
/* shades {set 3, value 2}: 0/1 asphalt, 2 thin line, 3 white line, 4 kerb red, 5 kerb white, 6 spare, 7 = see-through, the panorama shows (version 3); 8 + 2 * material + band for eight kinds of ground.
   Ground kind k: next to the road material k, beyond shl/shr material k ^ 1 (so 0 = sand, then sea; 2 = grass, then dark grass ...). Material 1 is water, or whatever lies deep below the road: its bands move with r1_cam.water, and above the flat horizon it is see-through, so that a raised road, a bridge or a coast road that climbs stands before the sky. */
enum { R1_ASPHALT = 0, R1_THIN = 2, R1_WHITE = 3, R1_RED = 4, R1_KERB = 5, R1_OPEN = 7, R1_GROUND = 8 };
static void r1_span(uint8_t *o, int a, int b, int s) { int x = (a + 3) >> 3, e = (b + 3) >> 3; if (x < 0) x = 0; if (e > 256) e = 256; for (; x < e; x++) o[x] = s; }
static int r1_line(r1_road *r, int y, uint8_t *o) {
    static const uint8_t TH[4] = {2, 10, 6, 14}; r1_row q; if (!r1_row_at(r, y, &q)) { memset(o, 0, 256); return 0; }
    int kb = q.cov > TH[y & 3], g = q.cov >= 9, w = q.wat >= 9, kl = q.kind & 7, kr = q.kind >> 3 & 7, xk[2] = {q.x - q.gap, q.x + q.gap}, hw = q.hw;
#define R1_G(k) ((k) == 1 ? q.high ? R1_OPEN : R1_GROUND + 2 + w : R1_GROUND + 2 * (k) + g)
    r1_span(o, 0, q.x, R1_G(kl ^ 1)); r1_span(o, q.x, 2048, R1_G(kr ^ 1)); r1_span(o, xk[0] - hw - q.sl, q.x, R1_G(kl)); r1_span(o, q.x, xk[1] + hw + q.sr, R1_G(kr));
    int kw = r1_mul(hw, 512); if (kw < 4) kw = 0; kw += hw; for (int i = 0; i < 2; i++) r1_span(o, xk[i] - kw, xk[i] + kw, kb ? R1_RED : R1_KERB);
    for (int i = 0; i < 2; i++) r1_span(o, xk[i] - hw, xk[i] + hw, R1_ASPHALT + g);
    int lw = r1_mul(hw, 256), wide = lw >= 12, wl = wide ? r1_mul(lw, 2048) : 4, part = r1_mul(16 * q.look + 16, hw), solid = wide ? R1_WHITE : R1_THIN, apart = q.gap >= hw; if (lw < 4 || part < 1) return 1;     /* under half a dot (about 120 m) lines are gone, under 1.5 dots they are one dot of the thin shade */
    for (int i = 0; i < 2; i++) {
        int l = xk[i] - hw, e = xk[i] + hw; if (!i || apart) r1_span(o, l + lw - wl, l + lw + wl, solid); if (i || apart) r1_span(o, e - lw - wl, e - lw + wl, solid);
        if (q.cov >= 3) for (l += part; l < e - 2 * lw; l += part) r1_span(o, l - wl, l + wl, wide && q.cov >= 9 ? R1_WHITE : R1_THIN);
    }
    return 1;
}
#endif
