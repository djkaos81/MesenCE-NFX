/* The order in which the polygon chips work through a picture: only needed when more than 192 are to be seen, for then those that come last are left out.
   Made from the chips themselves (pl_feed13.v, pl_xf13.v, pl_xf13f.v): the steps of the transform unit are carried out one by one, because the time each polygon takes decides which one comes next.  GPL-3.0-or-later */
#ifdef FARORDER
#define PO_FAST 1	/* NX-3D */
#else
#define PO_FAST 0	/* NX-3DZ */
#endif
#define PO_LO 44
#define PO_N 430
static const int32_t po_steps[2][PO_N] = {	/* registers and steps of the transform unit: pl_store13.v (depth chip), pl_store11.v (fast chip) */
{
	0x1ffff,0,8,0,0x200,1,0x1e0,0xf,0x10,0x7a,0x3ff,0x3bf,3,0,0,1,0,0,0,0x4000,0,0,0,0,0,0x4000,0,0,0,0,0,0,0,0x1fb0,0x3f000,0,0,0,0,0,0,0x1fb0,0x1000,0,0,0,0,0,0,
	0x1e66,0,0x3f000,0,0,0,0,0,0x1e66,0,0x1000,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x7a,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x177c,4,0x577d,4,0x977e,4,0x3e020,3,0x3e0a1,0xb,0x3e122,0xb,0x11fa3,0x4c,0x3e024,3,0x3e0a5,0xb,
	0x3e126,0xb,0x15fa7,0x4c,0x3e028,3,0x3e0a9,0xb,0x3e12a,0xb,0x19fab,0x4c,0xd8ff,4,0x3d8c6,3,0x258ac,0x10513,0x296b9,0x83,0x3d8c3,3,0xd8ba,0x18214,0xd7af,4,0x3d8c6,3,
	0x3d8c4,0x28113,0x3d8c6,3,0x3d8c4,0x2820b,0x3d9c6,3,0x3da45,0x28313,0x3d9c6,3,0x3da45,0x2840b,0x3d8c6,3,0x3d8b5,0x28013,0x3d8be,0x26003,0x3d8af,0x30833,
	0x3d8af,0xab33,0x218c4,7,0x258c5,7,0x298c6,7,0x2d8c3,0x27d07,0x3d8af,0xa173,0x3f2e2,3,0x3f360,0xb,0x3f3e1,0xb,0x11fed,0x56,0x3d8af,0xfcb3,0x3d8af,0x9b33,0x3d8e4,
	0x10503,0x218e0,7,0x258e1,7,0x298e2,7,0x2d8e3,7,0x3d8ec,0x11303,0x3d8f4,0x19203,0x3d8ec,3,0x3d8f4,0x13,0x3d8af,0x1b,0x3d8ec,3,0x258af,0xfb,0x3dcf0,3,0x3dce8,
	0x13,0x21fe8,0x4f,0x3dcf1,3,0x3dce9,0x13,0x25fe9,0x4f,0x3dcf2,3,0x3dcea,0x13,0x29fea,0x4f,0x3dcf3,3,0x3dceb,0x13,0x2dfeb,0x4f,0x3d8af,0xe8b3,0x3d8af,0x31033,
	0x3d8af,0xdff3,0x118e0,4,0x158e1,4,0x198e2,4,0xd8e3,0x27d04,0x3d8c6,3,0x3d8af,0x1b,0x3d844,3,0x258af,0xe3,0x3d8b0,3,0x18b9,0xc,0x3d845,3,0x258af,0xe3,0x3d8b2,3,
	0x1d8b9,0x14,0x3d8c0,3,0x3d8bb,0x28113,0x3d8b6,3,0x3d8c0,0x28213,0x3d8c7,3,0x3d8b8,0x28313,0x3d8b7,3,0x3d8c7,0x28413,0x198af,0x26e64,0x3d8af,0x30b33,0x29c36,
	3,0x3d8c7,3,0x3d8ba,0x30913,0x3d8af,0x18233,0x298c7,3,0x3d8af,0x27c33,0x3d8c0,3,0x5880,0x14,0x3d8c7,3,0x9887,0x14,0x3d8c3,0x31203,0x11883,0x14,0x3d8c6,
	0x31103,0x15886,0x27914,0x3c909,3,0x3c511,0x13,0x3cd11,0xb,0x3c919,0x38513,0x3c909,3,0x3c511,0x13,0x3cd11,0x13,0x3c919,0x850b,0x3c511,3,0x3c909,0x13,0x3cd11,0xb,
	0x3c919,0x13,0x3d8af,0x30a33,0x3e949,3,0x3e551,0x13,0x3d8af,0x1b,0x3e94c,3,0x3e554,0x13,0x398af,0xeb,0x3e4d4,3,0x3e8cc,0x13,0x358af,0xeb,0x3e94d,3,0x3e555,
	0x13,0x298af,0x6b,0x3e4d5,3,0x3e8cd,0x13,0x258af,0x3136b,0x3d8c0,0x30003,0x318c7,0x27f03,
}, {
	0x1ffff,0,8,0,0x200,1,0x1e0,0xf,0x10,0x7a,0x3ff,0x3bf,3,0,0,1,0,0,0,0x4000,0,0,0,0,0,0x4000,0,0,0,0,0,0,0,0x3000,0x3f800,0,0,0,0,0,0,0x3000,0x800,0,0,0,0,0,0,
	0x1800,0,0x3f800,0,0,0,0,0,0x1800,0,0x800,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x7a,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x177c,4,0x577d,4,0x977e,4,0x3e020,3,0x3e0a1,0xb,0x3e122,0xb,0x11fa3,0x4c,0x3e024,3,0x3e0a5,0xb,
	0x3e126,0xb,0x15fa7,0x4c,0x3e028,3,0x3e0a9,0xb,0x3e12a,0xb,0x19fab,0x4c,0xd8ff,4,0x3d8c6,3,0x258ac,0x10513,0x296b9,0x83,0x3d8c3,3,0xd8ba,0x18214,0xd7af,4,0x3d8c6,3,
	0x3d8c4,0x28113,0x3d8c6,3,0x3d8c4,0x2820b,0x3d9c6,3,0x3da45,0x28313,0x3d9c6,3,0x3da45,0x2840b,0x3d8c6,3,0x3d8b5,0x28013,0x3d8be,0x26003,0x3d8af,0x30833,
	0x3d8af,0xab33,0x218c4,7,0x258c5,7,0x298c6,7,0x2d8c3,0x27d07,0x3d8af,0xa173,0x3f2e2,3,0x3f360,0xb,0x3f3e1,0xb,0x11fed,0x56,0x3d8af,0xfcb3,0x3d8af,0x9b33,0x3d8e4,
	0x10503,0x218e0,7,0x258e1,7,0x298e2,7,0x2d8e3,7,0x3d8ec,0x11303,0x3d8f4,0x19203,0x3d8ec,3,0x3d8f4,0x13,0x3d8af,0x1b,0x3d8ec,3,0x258af,0xfb,0x3dcf0,3,0x3dce8,
	0x13,0x21fe8,0x4f,0x3dcf1,3,0x3dce9,0x13,0x25fe9,0x4f,0x3dcf2,3,0x3dcea,0x13,0x29fea,0x4f,0x3dcf3,3,0x3dceb,0x13,0x2dfeb,0x4f,0x3d8af,0xe8b3,0x3d8af,0x31033,
	0x3d8af,0xdff3,0x118e0,4,0x158e1,4,0x198e2,4,0xd8e3,0x27d04,0x3d8c6,3,0x3d8af,0x1b,0x3d844,3,0x258af,0xe3,0x3d8b0,3,0x18b9,0xc,0x3d845,3,0x258af,0xe3,0x3d8b2,3,
	0x1d8b9,0x14,0x3d8c0,3,0x3d8bb,0x28113,0x3d8b6,3,0x3d8c0,0x28213,0x3d8c7,3,0x3d8b8,0x28313,0x3d8b7,3,0x3d8c7,0x28413,0x3d8af,0x26e33,0x3d8af,0x30b33,0x29c36,
	3,0x3d8c7,3,0x3d8ba,0x30913,0x3d8af,0x18233,0x298c7,3,0x3d8af,0x27c33,0x3d8c0,3,0x5880,0x14,0x3d8c7,3,0x9887,0x14,0x3d8c3,3,0x11883,0x27b14,0x3c909,3,0x3c511,
	0x13,0x3cd11,0xb,0x3c919,0x38513,0x3c909,3,0x3c511,0x13,0x3cd11,0x13,0x3c919,0x850b,0x3c511,3,0x3c909,0x13,0x3cd11,0xb,0x3c919,0x13,0x3d8af,0x30a33,0x3e949,3,
	0x3e551,0x13,0x3d8af,0x1b,0x3e94c,3,0x3e554,0x13,0x398af,0xeb,0x3e4d4,3,0x3e8cc,0x13,0x358af,0xeb,0x31883,3,0x3d880,0x30003,0x3d887,0x30403,0x3d888,0x30103,
	0x3d88f,0x30503,0x3d890,0x30203,0x3d897,0x30603,0x3d898,0x30303,0x3d89f,0x30703,0,0,
} };
static const int32_t po_mul[16] = {0x3d2fb,0x3,0x212db,0x27f11,0x3c058,0x3,0x3c459,0xb,0x2c85a,0x27e4b,0x3f258,0x3,0x3f659,0xb,0x33a5a,0xfe4b};	/* the steps that multiply a run's matrix with the camera */
#define PO_S18(v) ((int32_t)((uint32_t)(v) << 14) >> 14)
#define PO_S36(v) ((int64_t)((uint64_t)(v) << 28) >> 28)
/* NX-3D from number 762 on: ONE store of 384 places for the picture on the screen and the one being made (pl_line15.v). fre = clock at which a place becomes free, wa = the place that is offered, ok = clock from which it is known to be free */
#define PO_NEVER ((int64_t)1 << 40)
/* NX-3DZ, number 763: the last word of a record can only be written while the line engine doesn't need that memory (free8 in pl_line16.v); a bit = 1: it needs it at that clock */
static uint8_t po_no8[95700]; static int po_has8;
static void po_need8(int64_t a, int64_t b) { if (!po_has8) return; if (a < 0) a = 0; if (b > 765500) b = 765500; for (; a < b && a & 7; a++) po_no8[a >> 3] |= 1 << (a & 7); for (; a + 8 <= b; a += 8) po_no8[a >> 3] = 255; for (; a < b; a++) po_no8[a >> 3] |= 1 << (a & 7); }
#define PO_NO8(k) ((k) >= 0 && (k) < 765500 && po_no8[(k) >> 3] >> ((k) & 7) & 1)
static int po_odd;	/* 762: in every other picture the console leaves out one dot, 9 clocks, before line 0 */
#define PO_END (po_odd ? 765323 : 765333)	/* the picture is over */
typedef struct {
	int64_t fre[384], ok, last, done;	/* clocks: last place taken, all work done */
	int wa, n, sent, all, limit, open;	/* open = 1: the chips with a half of 192 places for each picture, nothing waits */
	int16_t place[256]; int32_t when[256];	/* where each record lies, and the clock at which it was complete */
	int32_t over[256], work[960][2]; int nw;	/* clocks of the first 256 records that found the picture full; when the transform unit works (words of the program must wait then) */
} po_store;
static void po_seek(po_store *s, int64_t k, int64_t stop);
static void po_sent(po_store *o, int64_t t) {	/* a record is complete */
	if (t >= PO_END) return; if (o->sent - o->limit >= 0 && o->sent - o->limit < 256) o->over[o->sent - o->limit] = (int32_t)t; o->sent++; if (o->n >= o->limit) return;
	o->when[o->n] = (int32_t)t; o->last = t; if (o->open) { o->place[o->n] = o->n; o->n++; return; }
	o->place[o->n++] = o->wa; o->fre[o->wa] = PO_NEVER; o->wa = (o->wa + 1) % 384; po_seek(o, t + 1, PO_END);
}
static void po_seek(po_store *s, int64_t k, int64_t stop) { while (k < stop) { if (s->fre[s->wa] < k) { s->ok = k + 2; return; } s->wa = (s->wa + 1) % 384; k += 2; } s->ok = PO_NEVER; }
typedef struct { int32_t m[1024]; int fast, cr, made; po_store *store; uint8_t shut[100000]; } po_unit;	/* 0 to 511 registers and steps, 512 to 767 runs, camera and the steps of the matrices */
static int po_place(int f, int n, int rot, int x0, int x1, int x2, int x3, int pl, int slot) {
	int c = ((f >> 3) + rot + (f & 64 ? n : 0)) & 3, x = f & 4 && f & 3 ? (f & 8) | pl : f & 16 ? (f & 8 ? x3 : x2) : f & 8 ? x1 : x0;
	return (f & 0x7C) == 0x7C ? 0x1E0 | slot << 4 | n << 2 | (f & 3) : (f & 0x60) == 0x60 ? (x & 8 ? 0x80 : 0x40) | (x & 7) << 3 | (f & 7) : f & 32 ? f & 63 : c << 3 | (f & 7);
}
static int po_mix(int f, int n, int p, int cr) { int r = (f >> 3 & 3) == 3 ? p & 3 : f >> 3 & 3, c = (f & 7) == 4 ? n : f & 3; return f & 64 ? 512 | (f & 32 ? cr : 14) << 4 | r << 2 | c : (f & 32) | ((f & 5) == 5 ? 16 : 0) | r << 2 | c; }
/* one polygon (run `run`, its 32 bytes in slot `slot`), `go` = the clock at which it is taken up; *take = clock at which its slot is free again. Returns the clock at which the unit rests again; *sent = records */
#define PO_SHUT(c, v) { int64_t c_ = (c); if (c_ < 800000) { if (v) u->shut[c_ >> 3] |= 1 << (c_ & 7); else u->shut[c_ >> 3] &= ~(1 << (c_ & 7)); } }	/* clocks at which the feeder cannot read the table of the runs, because the unit needs the memory */
/* One step.  known: pc is a number the compiler knows and the step is one of the chip's own, which nothing can overwrite */
typedef struct { int64_t t, acc, dv; int pc, i, rot, rt, fl, any, r, h, e, w, k, ia, ib, p, s, seen, cl, cull, base, prio, dneg; } po_now;
#if defined __BYTE_ORDER__ && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define PO_BITS(x) __builtin_bswap16(x)
#else
#define PO_BITS(x) (x)
#endif
static inline __attribute__((always_inline)) int po_step(po_unit *u, po_now *v, const int fast, const int known, const int pc, int run, int slot, int nofog, int64_t *take, int *sent) {
		int32_t *M = u->m; int64_t t = v->t, acc = v->acc, dv = v->dv; int i = v->i, rot = v->rot, rt = v->rt, fl = v->fl, any = v->any, r = v->r, h = v->h, e = v->e, w = v->w, k = v->k, ia = v->ia, ib = v->ib, p = v->p, s = v->s, seen = v->seen, cl = v->cl, cull = v->cull, base = v->base, prio = v->prio, dneg = v->dneg;
		const int mix = pc >> 8 & 1, at = (pc & 511) * 2, lo = (known ? mix ? po_mul[at & 15] : po_steps[fast][at - PO_LO] : M[at]) & 0x3FFFF, hi = (known ? mix ? po_mul[at + 1 & 15] : po_steps[fast][at + 1 - PO_LO] : M[at + 1]) & 0x3FFFF, fa = lo & 127, fb = lo >> 7 & 127, fc = (hi << 18 >> 14 | lo >> 14) & 127, op = hi >> 3 & 7, sh = hi >> 6 & 3, tg = hi >> 8 & 127, cond = hi >> 15 & 7;
		int a = mix ? po_mix(fa, i, p, run) : fa == 62 ? 512 | run << 4 | 14 : po_place(fa, i, rot, r, ia, ib, w, p, slot), b = mix ? po_mix(fb, i, p, run) : po_place(fb, i, rot, r, ia, ib, w, p, slot), to, neg, word = fa == 127 && !mix, div = op > 3 && op != 6, jump, pj, moves, end = 0, next, again = 0, rn, last, ring = (lo >> 3 & 15) == 12;
		int64_t prod = (int64_t)PO_S18(M[a]) * PO_S18(M[b]), mag, q = 0, res; if (op == 0) acc = prod; else if (op == 1) acc = PO_S36(acc + prod); else if (op == 2) acc = PO_S36(acc - prod); neg = acc < 0; mag = neg ? -acc : acc; if (t < 799990) { uint16_t z; memcpy(&z, u->shut + (t >> 3), 2); z |= PO_BITS(0xD << (t & 7)); memcpy(u->shut + (t >> 3), &z, 2); } else { PO_SHUT(t, 1); PO_SHUT(t + 2, 1); PO_SHUT(t + 3, 1); } t += 4;
		if (div) {
			uint64_t n, rm; int c = op & 2 ? 6 : 14, big, wide = sh == 1 && !fast, narrow = op & 1, qs = fast ? neg ^ (narrow & dneg) : narrow ? neg ^ dneg : neg && sh != 1, j;
			n = op & 2 ? 0 : narrow ? (uint64_t)(mag & 0x3FFFFF) << 8 : (uint64_t)(mag & 0xFFFFFFF); rm = op & 2 ? mag & 0xFFFFFFF : narrow && !fast ? mag >> 22 & 0x3FFF : 0;
			if (op == 4 && wide) { n = prio & 256 ? (uint64_t)(prio & 255) << 2 : (uint64_t)8 << 23 | (uint64_t)(prio & 255) << 14; rm = 0; if (prio & 256) c = 0; }
			for (j = 2 * (c + 1); j && rm >= (uint64_t)dv; j--) { rm = (rm << 1 & 0xFFFFFFF) | (n >> 29 & 1); n = n << 1 & 0x3FFFFFFF; if (rm >= (uint64_t)dv) { rm = (rm - dv) & 0x7FFFFFF; n |= 1; } }	/* bit by bit as the circuit, as long as the quotient is too large */
			if (j) { int64_t x = (int64_t)(rm << j | n >> (30 - j)), y = (int64_t)((double)x / (double)dv), z = x - y * dv; y += (z >= dv) - (z < 0); n = (n << j & 0x3FFFFFFF) | (uint64_t)y; }	/* from there on an ordinary division: the remainder is smaller than dv, of 27 bits */
			if (fast) q = narrow ? (n >> 9 ? 511 : (int64_t)n) : n >> 13 ? 8191 : (int64_t)n;
			else { big = n >> 19 || (!wide && n >> 13 & 63) || (narrow && !wide && n >> 9 & 15); q = big ? (wide ? 131071 : narrow ? 511 : 8191) : wide ? (int64_t)(n >> 2 & 0x1FFFF) : (int64_t)(n & 8191); }
			if (qs) q = -q; if (op & 2 && sh == 3) q = n & 0x3FFF; PO_SHUT(t - 1, 0); t += c + 2; PO_SHUT(t - 2, 1); PO_SHUT(t - 1, 1);
		}
		res = sh == 0 ? (word ? acc & 255 : acc & 0x3FFFF) : sh == 1 ? (div && !fast ? q : acc >= (int64_t)1 << 31 ? 131071 : acc < -((int64_t)1 << 31) ? -131072 : acc >> 14) : sh == 2 ? acc >> 16 : q;
		rn = (r + 1) & 15; last = rn == e;
		if (mix) jump = cond == 1 ? !(i == 2 && p >> 1 & 1) : cond == 4 && !(p >> 1 & 1);
		else jump = cond == 1 ? (op != 6 ? 1 : sh == 0 ? !seen : sh == 1 ? !(any >> p & 1) : sh == 2 ? !last : p != 4) : cond == 2 ? neg || (nofog && op & 2) : cond == 3 ? !neg : cond == 4 ? i != 3 : cond == 7 ? neg : 0;
		pj = mix || cond == 1 || cond == 4 ? jump : cond == 2 || cond == 3;
		to = mix ? po_mix(fc, i, p, run) : po_place(fc, i, rot, r, ia, ib, w, p, slot); if ((fc & 63) != 63) M[to] = PO_S18(res);
		if (u->store && !mix && (fast ? cond == 6 && !(tg & 24) : (cond == 6 && !(tg & 31)) || (fc & 63) == 60 || (cond == 6 && (fc & 63) == 57)) && u->store->ok + 1 > t - 1) {	/* a record waits for its place; the table of the runs can be read meanwhile */
			int64_t k = t - 1, e = u->store->ok; if (e > PO_END) e = PO_END + 10; for (; k < e; k++) PO_SHUT(k, 0); PO_SHUT(e, 1); PO_SHUT(e + 1, 1); t = e + 2; if (e > PO_END) { v->t = t; return 1; }
		}
		if (u->store && !fast && !mix && po_has8 && cond == 6 && (fc & 63) == 57 && PO_NO8(t - 1)) {
			int64_t k = t - 1; while (PO_NO8(k)) { PO_SHUT(k, 0); k++; } while (PO_NO8(k + 1)) { PO_SHUT(k, 1); k++; while (PO_NO8(k)) { PO_SHUT(k, 0); k++; } } PO_SHUT(k, 1); PO_SHUT(k + 1, 1); t = k + 2; if (k > PO_END) { v->t = t; return 1; }
		}
		if (mix) moves = cond == 1 && i == 2 && p >> 1 & 1;
		else moves = (!fast && cond == 4 && (fc & 63) == 60 && i == 3) || (cond == 7 && neg && cull) || (cond == 2 && ring) || (cond == 1 && op == 6 && sh & 2) || (cond == 6 && ((tg & 31) == 11 || (tg & 31) == 16 || (fast && (tg & 31) == 7)));
		next = (pc + (jump ? (tg ^ 64) - 64 : 1)) & 511; { int ja = s ? (last ? h : rn) : r, jb = s ? r : last ? h : rn; ia = ja; ib = jb; }
		if (op == 3) { dv = mag & 0x7FFFFFF; dneg = neg; }
		if (word) { if (i == 0) base = acc >> 8 & 255; else if (i == 1) cull = acc >> 10 & 1; else if (i == 2) prio = (prio & 256) | (acc >> 8 & 255); else { prio = (prio & 255) | (acc >> 8 & 1) << 8; *take = t; } }
		if (fc == 100 && !mix) seen |= neg;
		if (fc == 123 && !mix) { w = (w + 1) & 15; if (w == h) end = 1; }
		if (mix) {
			if (cond == 4) p = p >> 1 & 1 ? 0 : p + 1;
			if (cond == 1) { int li = i == 2, lp = p >> 1 & 1; i = li ? 0 : i + 1; if (li) p = lp ? 0 : p + 1; if (li && lp) next = 96; }
		} else if (cond == 1 && op == 6) {
			if (sh == 1) seen = 0; else if (sh == 2) r = last ? h : rn; else if (sh == 3) { r = h; if (p != 4) p++; else { cl = 1; k = (h + 1) & 15; } }
		} else if (cond == 2) { if (ring) s = neg; }
		else if (cond == 4) {
			int i0 = i, r0 = r; i = (i + 1) & 3; if (i0 == 3) rot = rt; if (ring) { r = i0 == 0 ? k : last ? r : rn; if (i0 == 3) k = r0; }
			if (!fast && (fc & 63) == 60 && i0 == 3) { ++*sent; again = 1; if (u->store) po_sent(u->store, t); }
		} else if (cond == 5) { if (!neg) fl &= ~(1 << (tg & 7)); else any |= 1 << (tg & 7); }
		else if (cond == 7) again = neg && cull;
		else if (cond == 6) switch (tg & 31) {
			case 7: if (fast) { ++*sent; again = 1; }
				if (fast && u->store) po_sent(u->store, t); break;
			case 19: if (!fast) i = 0; break;
			case 8: prio = fast ? ((prio ^ (int)(acc >> 9)) & 256) | ((prio + (int)(acc >> 9)) & 255) : (prio + (int)(acc >> 9)) & 511; if (fl) end = 1; fl = 30; seen = any != 0; break;
			case 9: if (neg) rt = i; break;
			case 10: i = neg; break;
			case 11: again = fl != 0; fl = 30; break;
			case 16: { int e0 = e; h = e0; r = e0; if (w == e0) end = 1; e = w; } break;
		}
		if (again) { if (cl && ((k + 1) & 15) != e) { next = 169; i = rot = rt = 0; fl = 30; r = h; } else end = 1; }
		if (end) { PO_SHUT(t, 1); { v->t = t; return 1; } } if (jump != pj || moves) { PO_SHUT(t, 1); t += 2; ia = s ? (((r + 1) & 15) == e ? h : (r + 1) & 15) : r; ib = s ? r : ((r + 1) & 15) == e ? h : (r + 1) & 15; } v->pc = next;
		v->t = t; v->acc = acc; v->dv = dv; v->i = i; v->rot = rot; v->rt = rt; v->fl = fl; v->any = any; v->r = r; v->h = h; v->e = e; v->w = w; v->k = k; v->ia = ia; v->ib = ib; v->p = p; v->s = s; v->seen = seen; v->cl = cl; v->cull = cull; v->base = base; v->prio = prio; v->dneg = dneg; return 0;
}
/* one polygon.  Every step of the two programs gets its own piece of code: the compiler works out beforehand what each of them does */
#define PO_C1(n) case n: if (po_step(u, &v, fast, 1, n, run, slot, nofog, take, sent)) return v.t; break;
#define PO_C8(n) PO_C1(n) PO_C1(n + 1) PO_C1(n + 2) PO_C1(n + 3) PO_C1(n + 4) PO_C1(n + 5) PO_C1(n + 6) PO_C1(n + 7)
static inline __attribute__((always_inline)) int64_t po_walk(po_unit *u, const int fast, int run, int slot, int nofog, int64_t go, int64_t *take, int *sent) {
	po_now v = {0}; int guard = 0; v.t = go + 3; v.pc = u->made && u->cr == run ? 96 : 376; v.fl = 31; v.e = 4; *sent = 0; u->made = 1; u->cr = run; PO_SHUT(go + 1, 1);
	while (++guard < 4000) switch (v.pc) {
		PO_C8(376) PO_C8(96) PO_C8(104) PO_C8(112) PO_C8(120) PO_C8(128) PO_C8(136) PO_C8(144) PO_C8(152) PO_C8(160) PO_C8(168) PO_C8(176) PO_C8(184) PO_C8(192) PO_C8(200) PO_C8(208) PO_C8(216) PO_C8(224)
		default: if (po_step(u, &v, fast, 0, v.pc, run, slot, nofog, take, sent)) return v.t;
	}
	return v.t;
}
static __attribute__((noinline)) int64_t po_shape(po_unit *u, int run, int slot, int nofog, int64_t go, int64_t *take, int *sent) { return PO_FAST ? po_walk(u, 1, run, slot, nofog, go, take, sent) : po_walk(u, 0, run, slot, nofog, go, take, sent); }
#ifndef PO_PHASE
extern int po_phase;	/* common10.c.  Where the console's dots lie between the clocks of the chip, in ps: any value is as true as another, a console takes a new one at every start, and it moves from picture to picture.  With too much to do, a few polygons that are left out depend on it.  20400 = tests/nx3d-suite; tests/order and tests/762 take 19700 */
#define PO_PHASE po_phase
#endif
#define PO_TILE(l, j) ((PO_PHASE + (int64_t)(l) * 3175392 + (j) * 74496 - (po_odd && (l) > 0 ? 9312 : 0)) / 1000)	/* clocks of 20 ns: a line 341 dots, a tile 8 */
/* The order in which the chip takes the polygons of a picture (pl_feed13.v). Polygon n is read in the lines whose number is n modulo 8, at most four a line, and only when one of two places is free. py = fine line of the
   painting, which turns the lines.  id = run << 16 | number for each, *t = clock at which its last record left.  Returns how many polygons were done before the picture ended;
   with a store the last of them may be done in part, see store->n (records that have a place), sent (records in all) and all (1 = everything came in time) */
static int po_order(int fast, const int32_t *run, const uint16_t *mask, int runs, int fog, int fogs, const uint8_t *chr, int py, po_store *store, uint32_t *id, int max) {
	static po_unit u; int cl[8] = {0}, cn[8] = {0}, ws = 0, busy = 0, t8 = 0, n = 0, j, l, i, hr = -1, half = 0, wait = 0, mt = -1, c = 7; int64_t open[2] = {0, 0}, idle = 0, now;
	memset(&u, 0, sizeof u); u.fast = fast; u.store = store; for (i = 0; i < PO_N; i++) u.m[PO_LO + i] = po_steps[fast][i]; for (i = 0; i < 240; i++) u.m[512 + i] = run[i]; for (; i < 256; i++) u.m[512 + i] = po_mul[i - 240]; u.m[44] = fog; u.m[45] = fogs;
	for (l = -1; l < 240; l++) for (j = 0; j < 42; j++) {
		int64_t tb = PO_TILE(l + 1, j), te = j < 41 ? PO_TILE(l + 1, j + 1) : PO_TILE(l + 2, 0); int p = (2 * j + 2) % 84, y = l + (p >= 80 || j == 41), row, ask;
		if (p == 0) y = l + 1; if (busy && ++t8 == 8) {
			int r = cl[c], num, take_n; const uint8_t *g; int64_t tk = 0; int recs; busy = 0; row = (l + py) & 7; num = cn[c] * 8 + row; if (n < max) id[n] = (uint32_t)r << 16 | num;
			i = (run[16 * r + 12] + cn[c]) & 2047; g = chr + ((i >> 3) << 11 | (i & 7) << 7); for (i = 0; i < 16; i++) { int a = (i >> 2) << 4 | (i & 3) << 0, q = i * 2, v; const uint8_t *z = g; (void)a; v = z[(q >> 2) << 4 | (q >> 1 & 1) << 3 | row] | z[1024 + ((q >> 2) << 4 | (q >> 1 & 1) << 3 | row)] << 8; u.m[0x1E0 | ws << 4 | i] = (i & 3) == 3 ? v : (int16_t)v; }
			take_n = u.m[0x1E0 | ws << 4 | 7] >> 9 & 1; now = (idle > tb + 2 ? idle : tb + 2) + 1; idle = po_shape(&u, r, ws, take_n, now, &tk, &recs); if (store) { store->done = idle; if (store->nw < 960) { store->work[store->nw][0] = (int32_t)now; store->work[store->nw++][1] = (int32_t)(idle < PO_END ? idle : PO_END); } } if (store && idle >= PO_END) { store->all = 0; return n < max ? n + 1 : n; } if (!store && idle >= 765000) return n; if (n < max) n++; open[ws] = tk + 1; ws ^= 1; cn[c] = (cn[c] + 1) & 63;
		}
		if (p == 80) { c = (l + 1) & 7; half = wait = 0; mt = hr == cl[c] && hr < runs && run[16 * hr + 13] >> 17 & 1 ? cn[c] >> 1 : -1; }
		if (busy) continue; half = wait = 0;
		for (now = tb + 2; now < te; now++) {	/* the chip looks for the next one between two tiles, a clock for each that is masked out */
			int r = cl[c], ci = cn[c], end = r == runs, right = hr == r && !end, set = right ? run[16 * r + 13] >> 12 & 63 : 0, mk = set >> 5 & 1, in, bit, hit, more; row = (y + py) & 7; ask = now == tb + 2;
			in = right && ci * 8 + row < (run[16 * r + 13] & 1023); hit = mt == ci >> 1; bit = mk && mask[((set & 7) << 5 | ci >> 1) & 255] >> ((ci & 1) << 3 | row) & 1; more = right && in && (!mk || (hit && bit)); mt = mk ? ci >> 1 : -1;
			if (ask && y >= 0 && y < 240 && (p >= 80 || p <= 48) && more && now >= open[ws]) { busy = 1; t8 = 0; break; }
			if (end) break; if (more) { if (!ask) break; continue; }
			if (!right) { if (wait) { wait = 0; if (half) hr = r; else hr = -1; half ^= 1; } else wait = !(u.shut[now >> 3] >> (now & 7) & 1); } else if (!in) { cl[c]++; cn[c] = 0; mt = -1; if (store && cl[c] == runs && now > store->done) store->done = now; } else if (mk && hit && !bit) cn[c] = (ci + 1) & 63;
		}
	}
	if (store) for (store->all = !busy, i = 0; i < 8; i++) if (cl[i] < runs) store->all = 0;
	return n;
}
