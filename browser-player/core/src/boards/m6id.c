/* What all chips began with: the identification registers in $5F00-$5F0F. GPL-2.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
static uint8_t *wram; static uint8_t scratch, held; static uint32_t cyc; static uint8_t mirv;
int m6_fault = 0;	/* tests only: 1 = scratch register stuck */
static DECLFR(rd) {
	switch (A & 15) {
	case 0: return 'M'; case 1: return '6'; case 2: return 1; case 3: return 1;
	case 6: return scratch; case 7: return (uint8_t)~scratch;
	case 8: held = (cyc >> 8) & 255; return cyc & 255; case 9: return held;
	case 10: return 0xBC; case 11: return mirv; case 14: return 0x5A; case 15: return 0xA5;
	}
	return 0;
}
static DECLFW(wr) { if ((A & 15) == 6) scratch = m6_fault == 1 ? 0 : V; }
static void hook(int a) { cyc += a; }
void m6_keep(void) { KEEP("6SCR", scratch); KEEP("6HLD", held); KEEP("6CYC", cyc); }
static void power(void) {
	scratch = held = 0; cyc = 0;
	setprg8r(0x10, 0x6000, 0); setprg32(0x8000, 0); setchr8(0);
	SetReadHandler(0x6000, 0xFFFF, CartBR); SetWriteHandler(0x6000, 0x7FFF, CartBW);
	SetReadHandler(0x5F00, 0x5F0F, rd); SetWriteHandler(0x5F00, 0x5F0F, wr);
}
void Mapper700_Init(CartInfo *info) {
	info->Power = power; MapIRQHook = hook; mirv = info->mirror == MI_V;
	wram = (uint8_t *)FCEU_gmalloc(8192); SetupCartPRGMapping(0x10, wram, 8192, 1);
}
void m6_rd_wr_power(readfunc *r, writefunc *w) { power(); *r = rd; *w = wr; }	/* the polygon and dungeon chips begin with these registers */
#ifdef LOGS
int m6_snd_n = 0; uint32_t m6_snd[LOGS];
#endif
int32_t e_run[256]; int m6_prof_n = 0; int64_t m6_prof[1 << 16];

