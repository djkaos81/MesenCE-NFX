/* figunit.h: the figure unit (fig_unit.v) in whole numbers, bit by bit. GPL-2.0-or-later */
#include <stdint.h>
typedef struct { uint64_t op[128]; uint32_t mem[256]; int64_t clocks; } fgunit;
static int fg_s18(uint32_t v) { return (int)(v << 14) >> 14; }
static int fg_ad(int a, int e, int best, int slot) { return a & 0x80 ? 0x80 | (a & 0x40 ? best : e) << 3 | (a & 7) : a & 0x40 ? 0x40 | (slot & 7) << 3 | (a & 7) : a; }
static void fg_run(fgunit *f, uint32_t *list, int *best) {	/* list: words 0 to 63 = 16 pictures of four words, nearest first */
	int pc = 32, e = 0, slot = 0, n; int32_t acc = 0; f->clocks = 0;
	for (n = 0; n < 100000; n++) {
		uint64_t o = f->op[pc]; int t = o >> 33 & 7, tg = o & 255, w; int64_t p; f->clocks += 5;
		if (t == 7) break;
		p = (int64_t)fg_s18(f->mem[fg_ad(o >> 16 & 255, e, *best, slot)]) * fg_s18(f->mem[fg_ad(o >> 8 & 255, e, *best, slot)] & (o >> 30 & 1 ? 511 : 0x3FFFF));
		acc = (o >> 31 & 1 ? 0 : acc) + (int32_t)(p >> 9); acc = (int32_t)((uint32_t)acc << 10) >> 10; w = acc >> 4 & 0x3FFFF; pc++;
		if (t == 1 || t == 2) { if (!((tg & 0xC0) == 0x40 && slot > 7)) f->mem[fg_ad(tg, e, *best, slot)] = w; }
		if (t == 2) list[slot << 2 | (tg & 3)] = w;
		if (t == 3 && acc < 0) pc = tg & 127;
		if (t == 4 && acc < 0) *best = e;
		if (t == 5) { if (e != 15) pc = tg & 127; e = (e + 1) & 15; }
		if (t == 6 && slot != 0) pc = tg & 127;
		if (o >> 32 & 1) slot = (slot + 1) & 15;
	}
}
