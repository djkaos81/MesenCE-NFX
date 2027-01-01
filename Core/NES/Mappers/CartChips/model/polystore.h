/* NX-3D: when the line engine gives the places of the picture on the screen free again (pl_line15.v, pl_fill14 in pl_line14.v), clock by clock, because the next picture may wait for them.  GPL-3.0-or-later */
static int ps_pix(int v) { v = (int)((uint32_t)v << 12) >> 12; return v < 0 ? 0 : v >> 17 ? 256 : v >> 9; }
#define PS_W20(v) ((int)((uint32_t)(v) << 12) >> 12)
#ifdef FARORDER
#define PS_STRIP(q) (q)->strip
#else
#define PS_STRIP(q) 0	/* NX-3DZ has none */
#endif
/* What the line engine makes of a picture.  drop[i] = 1: record i never appears, because 128 others lay on its first line or that line was left out; blank[y] = so many dots at the left of line y are empty: the pixel stage sees a line only when the engine has begun the next one, and one that was left out never;
   late[] = clocks at which COUNT_LATE went up, returns how many */
/* r = the n records that are shown, place = where each lies; clock 0 = the console begins the line before the picture.  places = 384: one store for two pictures, else as many records are looked through as there are.  extra = clocks the filler needs before a span */
static int ps_lines(const urec *r, const int16_t *place, int n, int64_t *fre, int places, int extra, uint8_t *drop, int16_t *blank, int32_t *late_at) {
	static struct { int i, k[2], ex[2], es[2]; } act[129]; int16_t at[384]; int na = 0, y, p, a, w, e, late_n = 0, was = -1; int64_t c, fb = -PO_NEVER, ready = -PO_NEVER;
	for (p = 0; p < 384; p++) { at[p] = -1; fre[p] = -PO_NEVER; } for (a = 0; a < n; a++) { at[place[a]] = a; fre[place[a]] = PO_NEVER; }
	po_has8 = places == 384 && extra == 2; if (po_has8) memset(po_no8, 0, sizeof po_no8);
	memset(drop, 0, n); memset(blank, 0, 240 * sizeof *blank); for (a = 0; a < n; a++) drop[a] = 1;
	for (y = 0; y < 241; y++) {
		int mid = 4 * y + 2, hit = 0; c = y ? PO_TILE(y - 1, 31) + 1 : -66000; if (c <= ready) c = ready + 1;
		if (y && c > PO_TILE(y - 1, 38) + 1) late_at[late_n++] = (int32_t)PO_TILE(y - 1, 38) + 1; if (y && y < 240 && c > PO_TILE(y, 31) + 1) { blank[y] = blank[was] = 256; continue; }
		if (was >= 0 && !blank[was]) for (a = 0; a < 32; a++) { int64_t d = c - (a < 4 ? PO_TILE(was, 38 + a) : PO_TILE(was + 1, a - 4)) - 5; if (d <= 0) break; blank[was] = a * 8 + (d < 8 ? (int)d : 8); }	/* the pixel stage reads a dot each clock from 5 after a tile's end on */ was = y; if (y == 240) break; c += (y || places < 384 ? 2 : 771) + po_has8;
		for (p = 0; p < places; p++, c++) { int late; hit = 0; if (at[p] < 0) continue; late = mid - r[at[p]].y[0]; if (late < 0 || (y && late > 3)) continue; if (na == 128) { c++; continue; } drop[at[p]] = 0; hit = 1; act[na].i = at[p]; act[na].k[0] = act[na].k[1] = 0; na++; po_need8(c + 1, c + 6); c += 6; }
		c += !hit;
		for (a = w = 0; a < na; a++) {	/* c = the clock at which the walk takes the next one */
			const urec *q = r + act[a].i; int fresh = 0, gone = 0, x0, x1, far1 = q->y[1] < q->y[3]; int *k = act[a].k, *ex = act[a].ex, *es = act[a].es; c += 3; po_need8(c - 1, c);
			for (e = 0; e < 2;) {
				int m = k[e], i = (e ? 1 - m : m - 1) & 3, j = (e ? -m : m) & 3;
				if (m && q->y[j] > mid) {
					if (fresh) { int d = q->x[j] - q->x[i], h = q->y[j] - q->y[i]; int64_t g = ((int64_t)((d < 0 ? -d : d) & 8191) << 9) / (h > 0 ? h : 1); if (g > 131071) g = 131071; es[e] = d < 0 ? -(int)g : (int)g; ex[e] = PS_W20(q->x[i] * 128 + (int)(((int64_t)es[e] * (mid - q->y[i])) >> 2)); fresh = 0; po_need8(c, c + 1); po_need8(c + 25, c + 27); c += 27; continue; }
					e++; po_need8(c, c + 1); if (e < 2 || !PS_STRIP(q)) c++; else c += 25; continue;
				}
				if (PS_STRIP(q) ? m != 0 : m == 3) { gone = 1; break; }
				k[e] = PS_STRIP(q) ? (far1 ^ e ? 2 : 1) : m + 1; fresh = 1; po_need8(c, c + 1); c++;
			}
			if (gone) { po_need8(c, c + 1); fre[place[act[a].i]] = ++c; continue; }
			{ int64_t c0 = c; if (c < fb) c = fb; po_need8(c0, c + 2); } { int s = ex[1] < ex[0]; x0 = ps_pix(ex[s ? 1 : 0] + 255); x1 = ps_pix(ex[s ? 0 : 1] + 255); } c += 2; if (x1 > x0) fb = c + 1 + extra + 2 * (((x1 - 1) >> 2) - (x0 >> 2) + 1);
			ex[0] = PS_W20(ex[0] + es[0]); ex[1] = PS_W20(ex[1] + es[1]); act[w++] = act[a];
		}
		na = w; ready = c + 2 > fb + 1 ? c + 2 : fb + 1;
	#ifdef PS_LOG
		printf("R %ld %d\n", (long)ready, y);
	#endif
	}
	return late_n;
}
#ifdef PS_BOARD
/* The chip's clock (20 ns) and what depends on it: the counters, DRAW_DONE and the words of the program, the same for NX-3D and NX-3DZ */
static struct { uint64_t since; int32_t late[241]; int nlate, nover, tl, to, miss, shown; int pend, xa; int32_t v; int64_t at; } ck_;	/* since: processor cycle at which the picture began; tl, to: how many are counted already; pend: a word waits */
#ifndef PS_BEGIN
#ifdef CC_SHIM
#define PS_BEGIN 3000
#else
#define PS_BEGIN 5800	/* the board hears of a new picture so many clocks after the chip; by tests/regress, case 17 */
#endif
#endif
static int64_t ck_now(void) { int64_t c = (int64_t)(timestampbase + timestamp - ck_.since); return c > 1000000 ? PO_NEVER : c * 279365 / 10000 + PS_BEGIN; }
static void ck_count(int *lost, int *late, int64_t now) {	/* the counters as they stand now; both stop at 255 */
	while (ck_.tl < ck_.nlate && ck_.late[ck_.tl] <= now) { ck_.tl++; ++*late; } while (ck_.to < ck_.nover && store_.over[ck_.to] <= now) { ck_.to++; ++*lost; } if (ck_.miss && now > PO_END) { ck_.miss = 0; ++*lost; }
	if (*lost > 255) *lost = 255; if (*late > 255) *late = 255;
}
static int64_t ck_rest(int64_t now) { int a = 0, b = store_.nw; while (a < b) { int m = (a + b) / 2; if (store_.work[m][1] < now) a = m + 1; else b = m; } return a < store_.nw && store_.work[a][0] <= now ? store_.work[a][1] + 1 : now; }	/* when the transform unit next takes a word */
static int ck_word(int xa, int32_t v, void (*put)(int, int32_t)) {	/* a word for the runs or the camera; returns 1 if the one before it was still waiting and is lost */
	int64_t now = ck_now(); int gone = 0; if (ck_.pend) { if (now <= ck_.at) gone = 1; else put(ck_.xa, ck_.v); } ck_.pend = 1; ck_.xa = xa; ck_.v = v; ck_.at = ck_rest(now); if (ck_.at <= now) { ck_.pend = 0; put(xa, v); } return gone;
}
#endif
