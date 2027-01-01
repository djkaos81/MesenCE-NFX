/* GPL-2.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
#include "keepunit.h"
#include "figunit.h"
fgunit m9_f; static int f_best, k_r716; static uint64_t f_done, f_cast; uint32_t m9_ftime, m9_fruns; extern uint64_t timestampbase;	/* 716: the figure unit; when it and the caster are ready, in cycles of the 6502 */
#define NOW (timestampbase + timestamp)
extern int m6_fault; extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); extern int m6_snd_n; extern uint32_t m6_snd[LOGS];
/* Mapper 710 (hdl/mapper_m9_keep.v): textured dungeon, 8 program banks of 16 KB, sound at $5400. keepunit.h calculates the pictures with whole numbers as the design does,
   when the last line of the dungeon has been shown; the counters of the real circuit (clocks of a line, pauses, bus faults) are made up. */
static int k_r712 = 0;	/* mapper 712: 711 with texture detail by distance and one ray for two dots; bits of the drift word that keepunit.h always obeys */
static int k_r711 = 0;	/* mapper 711: pictures stored as runs */
static int k_r713 = 0;	/* mapper 713: 710 with a steadier caster, detail bits, and figures as patterns of the console's sprites (see k_under in keepunit.h) */
extern int (*m9_spr)(int nth, uint8_t *p0, uint8_t *p1); extern int m9_sprn; int m9_sprbad;	/* sprites with table 0 on a line whose number differs from the columns of the list */
static uint8_t s_now[240][16], s_n[240];
kunit m9_k; uint8_t m9_shown;
#define k m9_k
 uint8_t *m9_wram; static uint8_t o_now[240 * 96], k_on, k_onr, k_rdy, k_bank, k_lines, k_lr, k_tab, k_prg, k_id, k_again, k_scr, k_ct, k_cm, k_fulls, k_late; static uint16_t k_ix, k_sum; static uint8_t k_sh[5];
uint8_t m9_again; uint64_t m9_when[4]; int m9_log_n = 0; uint32_t m9_log[1 << 16];	/* tests: cpu cycles since power at every $5FF0 + n write: n << 28 | cycles */
extern int m9_nrows; uint8_t m9_pads[40000], m9_padadr = 0; uint16_t m9_sums[40000]; uint8_t m9_sent[40000], m9_done[40000]; static int c_step, d_step;	/* tests: buttons and checksum of every step */
static keye k_e; static int k_b, k_own;
static void oneline(int y) {	/* line y as the circuit does it: one line ahead of the screen, with the map as it is at that moment */
	uint16_t sh[256]; uint8_t dep[256]; if (!k_on || y >= k_lines) return;
	k_line(&k, &k_e, y, sh, dep); if (y > 1) (k.runs ? k_runs : k_pics)(&k, k.list[k_b], &k_e, y, sh, dep); k_pixels(&k, k.list[k_b], sh, y, o_now + y * 96); s_n[y] = k_sprites(&k, k.list[k_b], sh, y, s_now[y]);
}
static void work(void) {
	if (k_rdy) { k_rdy = 0; k_bank ^= 1; d_step = c_step; } else { if (k_again < 255) k_again++; if (m9_again < 255) m9_again++; }
	k.chr = CHRptr[0]; m9_shown = k_bank; k_eye(k.list[k_bank] + 64, &k_e); k_cast(&k, &k_e); f_cast = NOW + k.clocks / 28; k_b = k_bank; { int over = (int)k.clocks - (262 - k_lines) * 3175; if (over > 0) { over = over / 1587 + 1; chip_note(CN_WALLS, 1); k_late = k_late + over > 255 ? 255 : k_late + over; } if (k.full) chip_note(CN_PARTS, 1); }	/* how many lines are late until the chip has caught up: estimate, a line takes about half its time */
	k_ct = (uint8_t)(k.clocks >> 8 > 255 ? 255 : k.clocks >> 8); if (k_ct > k_cm) k_cm = k_ct; if (k.full && k_fulls < 255) k_fulls++;
}
static void newpic(void) {
	k_id++; k_lines = k_lr; if (!k_onr) k_on = 0; else if (!k_on) { work(); k_on = 1; }
	k_own = d_step; oneline(0); oneline(1);
}
static void endpic(void) {	/* the circuit shows the sum of a picture when the picture is over */
	int i; uint16_t s = 0; if (!k_on) return; { int y, j; for (y = 0; y < k_lines; y++) { for (i = 0; i < 96; i++) s = (uint16_t)((s << 1 | s >> 15) + o_now[y * 96 + i]); if (y + 1 < k_lines) for (j = 0; j < 2 * s_n[y + 1]; j++) s = (uint16_t)((s << 1 | s >> 15) + s_now[y + 1][j]); } }
	k_sum = s ^ (m6_fault == 2 && (k_id & 255) == 200); if (k_own >= 0 && k_own < 40000) m9_sums[k_own] = k_sum;
}
static int spr9(int nth, uint8_t *p0, uint8_t *p1) {	/* patterns for the nth sprite with table 0 on the next line; nth < 0: all sprites of the line are known */
	int y = scanline + 1; if (!k_on || y < 1 || y >= k_lines) return 0;
	if (nth < 0) { if (~nth != s_n[y]) m9_sprbad++; return 0; }
	if (nth >= s_n[y]) { *p0 = *p1 = 0; return 1; } *p0 = s_now[y][2 * nth]; *p1 = s_now[y][2 * nth + 1]; return 1;
}
static int before9;
static void tile9(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1) {
	int y = scanline > 239 ? 0 : scanline; const uint8_t *w;
	if (y < before9) { newpic(); before9 = y; } if (y > before9) { before9 = y; oneline(y + 1); } if (x == 31 && y == 239) endpic();
	 if (!k_on || y >= k_lines) return;
	*at = *p0 = *p1 = 0; if (x >= 0 && x < 32) { w = o_now + (y * 32 + x) * 3; *at = w[0]; *p0 = w[1]; *p1 = w[2]; }
	if (x == 31 && y == k_lines - 1) work();
}
extern uint8_t m9_bank; extern uint32_t m9_time[64]; uint32_t m9_rows[40000][24]; int m9_nrows = 0;	/* tests: time of every task between two $5FF0 */
static uint8_t k_vis, k_low;	/* the final chip: banks of picture memory, during the picture and for $2007 */
static int k_r714, k_wb;	/* window of the work memory: 0 closed */
static void bank9(void) { m9_bank = k_prg; if (!k_r714 || k_wb) setprg8r(0x10, 0x6000, k_r714 ? k_wb & 7 : 0); setprg16(0x8000, k_prg); setprg16(0xC000, 7); setchr8(k_vis); }
static int k_final;
#define PP_VIS k_vis
#define PP_LOW k_low
#include "ppuport.h"
static DECLFR(rd9) {
	switch (A & 63) {
	case 0: return 'M'; case 1: return '9'; case 2: return k_r716 ? 16 : k_r714 ? 14 : k_r713 ? 13 : 10 + k_r711 + k_r712; case 3: return 1; case 6: return k_scr; case 7: return (uint8_t)~k_scr; case 4: return m9_f.mem[k_ix & 255] & 255; case 5: return m9_f.mem[k_ix & 255] >> 8 & 255; case 8: return m9_f.mem[k_ix & 255] >> 16 & 3; case 10: return k_r716 ? 0xCC : k_r714 ? 0xCA : k_r713 ? 0xC9 : 0xC6 + k_r711; case 14: return 0x5A; case 15: return 0xA5;
	case 16: return k_rdy << 7 | (NOW < f_done) << 6 | k_on; case 32: return k_sum & 255; case 33: return k_sum >> 8; case 34: return k_id; case 35: return k_again; case 36: return m6_fault == 4 ? 240 : 241; case 37: return k_late; case 38: return m6_fault == 5;
	case 39: return m6_fault == 6; case 40: return 0x82; case 41: return 5; case 42: return k_ct; case 43: return 0x9A; case 44: return k.used & 255; case 45: return k.twin << 7 | k.used >> 8; case 46: return k_cm; case 47: return k_fulls; case 62: return 7;
	}
	return 0;
}
static DECLFW(wr9) {
	uint64_t v; int i;
	switch (A & 63) {
	case 4: if (k_r716) { fg_run(&m9_f, k.list[k_bank ^ 1], &f_best); m9_ftime += m9_f.clocks; m9_fruns++; f_done = (NOW < f_cast ? f_cast : NOW) + m9_f.clocks / 28 + 1; } return;
	case 6: k_scr = m6_fault == 1 ? 0 : V; return; case 16: k_onr = V & 1; return; case 17: k_lr = V; return; case 18: k_tab = V & 7; return; case 19: k_ix = (k_ix & 0x700) | V; return; case 20: k_ix = (k_ix & 255) | (V & 7) << 8; return;
	case 21: case 22: memmove(k_sh, k_sh + 1, 4); k_sh[4] = V; if ((A & 63) == 21) return;
		for (v = 0, i = 4; i >= 0; i--) v = v << 8 | k_sh[i]; i = k_ix; k_ix = (k_ix + 1) & 0x7FF; if (k_r716 && NOW < f_done && (k_tab == 7 || (k_tab == 2 && i & 96))) chip_note(CN_FIGURES, 1);
		switch (k_tab) {
		case 0: k.list[k_bank ^ 1][i & 127] = (uint32_t)(v >> 16) & 0x3FFFF; break; case 1: k.map[i & 1023] = (v >> 24) & 0x1FF; break; case 2: if (k_r716 && i & 96) m9_f.op[i & 127] = v & 0xFFFFFFFFFULL; else k.type[i & 31] = v & 0xFFFFFFFFFULL; break; case 7: if (k_r716) m9_f.mem[i & 255] = (uint32_t)(v >> 16) & 0x3FFFF; break; case 3: k.colour[i & 255] = (v >> 24) & 0x1FF; break;
		case 4: k.shade[i & 511] = (v >> 24) & 0x1FF; break; case 5: k.pair[i & 63] = (uint32_t)(v >> 8); break; case 6: for (v = 0; v < 4; v++) k.tex[i * 4 + v] = V >> (2 * v) & 3; break;
		} return;
	case 23: if (k_r716 && NOW < f_done) chip_note(CN_FIGURES, 1); k_rdy = 1; c_step = m9_nrows - 1; if (c_step >= 0 && c_step < 40000) m9_sent[c_step] = scanline > 240 ? 0 : scanline < 0 ? 0 : scanline; return;	/* line on which the picture was sent, 0 in the vertical pause */ case 24: k_again = k_cm = k_fulls = k_late = 0; return; case 25: k_prg = V & (k_r714 ? 31 : 7); bank9(); return; case 56: if (k_final) { k_vis = V & 63; bank9(); } return; case 57: if (k_final) k_low = V; return; case 58: k_wb = chip_window(V); bank9(); return;
	}
}
static DECLFW(snd9) { if (m6_snd_n < LOGS) m6_snd[m6_snd_n++] = (uint32_t)k_id << 17 | (A & 511) << 8 | V; }
static DECLFW(mark9) { if ((A & 15) == 4 && m9_nrows > 0 && m9_nrows <= 40000) m9_done[m9_nrows - 1] = scanline > 240 ? 0 : scanline < 0 ? 0 : scanline; if (!(A & 15) && m9_nrows < 40000) { m9_pads[m9_nrows] = RAM[m9_padadr]; memcpy(m9_rows[m9_nrows++], m9_time, sizeof m9_rows[0]); memset(m9_time, 0, sizeof m9_time); } if (m9_log_n < 1 << 16) m9_log[m9_log_n++] = (uint32_t)(A & 15) << 28 | ((uint32_t)(timestampbase + timestamp) & 0xFFFFFFF); }
static DECLFR(rdw9) { return k_r714 && !k_wb ? X.DB : CartBR(A); }
static DECLFW(wrw9) { if (!k_r714 || k_wb && k_wb != 8) CartBW(A, V); }
extern CartInfo iNESCart;
static void restore(int v) { (void)v; k.chr = CHRptr[0]; bank9(); if (k_final) PPUCHRRAM = 0; }
static void keep_(void) {	/* everything the chip holds between two pictures */
	KEEPTO("CHIP", k, chr); KEEPFROM("LIST", k, l); KEEP("FIGU", m9_f); KEEP("FBST", f_best); KEEP("FDON", f_done); KEEP("FCST", f_cast); KEEP("SNOW", s_now); KEEP("SN  ", s_n); KEEP("ONOW", o_now); KEEP("ON  ", k_on); KEEP("ONR ", k_onr); KEEP("RDY ", k_rdy); KEEP("BANK", k_bank); KEEP("LINS", k_lines); KEEP("LINR", k_lr);
	KEEP("TAB ", k_tab); KEEP("PRG ", k_prg); KEEP("ID  ", k_id); KEEP("AGAN", k_again); KEEP("SCR ", k_scr); KEEP("CT  ", k_ct); KEEP("CM  ", k_cm); KEEP("LATE", k_late); KEEP("FULL", k_fulls); KEEP("IX  ", k_ix); KEEP("SUM ", k_sum); KEEP("SH  ", k_sh); KEEP("EYE ", k_e); KEEP("BSHW", k_b); KEEP("LAST", before9); KEEP("WBNK", k_wb); KEEP("VIS ", k_vis); KEEP("LOW ", k_low); KEEPRAM("WRAM", m9_wram, 65536); KEEPCHR(); GameStateRestore = restore;
}
static void power9k(void) {
	keep_(); before9 = 0; k_vis = k_low = 0; k_final = k_r716 && chip_final(&iNESCart); if (k_final) pp_install();	k_wb = 0; f_done = f_cast = 0; f_best = 0; memset(&m9_f, 0, sizeof m9_f);
	memset(&k, 0, sizeof k); k.fig = k_r716; k.runs = k_r711; k.steady = k.own = k_r713; m9_spr = k_r713 ? spr9 : 0; m9_sprbad = 0; memset(o_now, 0, sizeof o_now); k_on = k_onr = k_rdy = k_bank = k_prg = k_id = k_again = k_cm = k_late = 0; k_lines = k_lr = 208; m6_snd_n = m9_log_n = 0; bank9();
	SetReadHandler(0x8000, 0xFFFF, CartBR); SetReadHandler(0x6000, 0x7FFF, rdw9); SetWriteHandler(0x6000, 0x7FFF, wrw9); SetReadHandler(0x5F00, 0x5F3F, rd9); SetWriteHandler(0x5F00, 0x5F3F, wr9); SetWriteHandler(0x5400, 0x55FF, snd9); SetWriteHandler(0x5FF0, 0x5FFF, mark9); m6_bg = tile9;
}
void Mapper710_Init(CartInfo *info) { k_r711 = k_r712 = k_r713 = k_r714 = k_r716 = 0; info->Power = power9k; m9_wram = (uint8_t *)FCEU_gmalloc(65536); SetupCartPRGMapping(0x10, m9_wram, 65536, 1); memset(m9_wram, 0xFF, chip_saves(info, m9_wram)); }
void Mapper711_Init(CartInfo *info) { Mapper710_Init(info); k_r711 = 1; }
void Mapper712_Init(CartInfo *info) { Mapper710_Init(info); k_r711 = k_r712 = 1; }
void Mapper713_Init(CartInfo *info) { Mapper710_Init(info); k_r713 = 1; }
void Mapper714_Init(CartInfo *info) { Mapper713_Init(info); k_r714 = 1; }
void Mapper716_Init(CartInfo *info) { Mapper714_Init(info); k_r716 = 1; }
