/* chipglue.c : stands between the chip models (written for FCEUmm's boards) and this emulator.  One game at a time; CartChips.cpp changes over between several.  SPDX-License-Identifier: GPL-3.0-or-later */
#include "mapinc.h"
#include "chipstate.h"
#include "chipglue.h"
const uint8_t cc_norecord[256]; CartInfo cc_cart; int cc_scanline; uint8_t cc_ppu[4]; struct cc_cpu_ cc_x; uint8_t cc_xoffset; uint8_t *cc_chrptr[32]; uint32_t cc_chrsize[32]; uint8_t cc_chrram; uint8_t *cc_vnapage[4]; uint64_t cc_time;
void (*cc_cpu_hook)(int), (*cc_line_hook)(void), (*cc_restore)(int); void (*chip_line)(int); extern void (*chip_stop)(void); uint32_t m6_addr; uint8_t m9_bank; uint32_t m9_time[64];
void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); int (*m9_spr)(int nth, uint8_t *p0, uint8_t *p1);
static cc_host host; static readfunc rd_[65536]; static writefunc wr_[65536]; static uint8_t *chip[32], *page[8], page_w[8]; static uint32_t chip_n[32]; static int bank8, irq_; static cc_piece piece[128]; static int pieces; static void *mem_[8]; static int mems; static uint32_t port;
static uint8_t snd[512]; static uint32_t lf = 1;
static DECLFR(open_r) { return cc_x.DB; }
static DECLFW(open_w) { }
static DECLFR(port_r) { return cc_chr_read(port); }
static DECLFW(port_w) { if (cc_chrram >> (port >> 10 & 7) & 1) cc_chrptr[0][((uint32_t)bank8 << 13 | (port & 8191)) & (cc_chrsize[0] - 1)] = V; }
void cc_set_read(int32_t a, int32_t b, readfunc f) { for (; a <= b; a++) rd_[a] = f; }
void cc_set_write(int32_t a, int32_t b, writefunc f) { for (; a <= b; a++) wr_[a] = f; }
readfunc cc_get_read(int32_t a) { return rd_[a]; }
writefunc cc_get_write(int32_t a) { return wr_[a]; }
void cc_prg_chip(int c, uint8_t *p, uint32_t n, int ram) { chip[c] = p; chip_n[c] = n; }
void cc_chr_chip(int c, uint8_t *p, uint32_t n, int ram) { }
void cc_prg8r(int c, uint32_t a, uint32_t v) { page[a >> 13] = chip[c] + ((v << 13) & (chip_n[c] - 1)); page_w[a >> 13] = c != 0; }
void cc_prg16(uint32_t a, uint32_t v) { cc_prg8r(0, a, v * 2); cc_prg8r(0, a + 8192, v * 2 + 1); host.prg(host.me, a >> 14 & 1, v & (chip_n[0] / 16384 - 1)); }
void cc_prg32(uint32_t a, uint32_t v) { cc_prg16(a, v * 2); cc_prg16(a + 16384, v * 2 + 1); }
void cc_chr8(uint32_t v) { v &= cc_chrsize[0] / 8192 - 1; if ((int)v != bank8) { bank8 = v; host.chr(host.me, v); } }
DECLFR(cc_cart_read) { return page[A >> 13] ? page[A >> 13][A & 8191] : cc_x.DB; }
DECLFW(cc_cart_write) { if (page_w[A >> 13]) page[A >> 13][A & 8191] = V; }
void cc_keep(void *v, uint32_t n, int type, const char *name) { int i; for (i = 0; i < pieces; i++) if (piece[i].data == v) return; if (pieces < 128) { piece[pieces].name = name; piece[pieces].data = v; piece[pieces++].size = n; } }
void cc_irq_on(int w) { if (!irq_) host.irq(host.me, 1); irq_ |= w; }
void cc_irq_off(int w) { if (irq_ && !(irq_ & ~w)) host.irq(host.me, 0); irq_ &= ~w; }
void *cc_alloc(uint32_t n) { return mems < 8 ? mem_[mems++] = calloc(1, n) : 0; }
/* the project's rules for saves and headers, as in the test core */
int chip_saves(CartInfo *c, uint8_t *ram) { int n = !c->battery ? 0 : c->PRGRamSaveSize > 65536 ? 65536 : c->PRGRamSaveSize > 0 ? c->PRGRamSaveSize : 8192; c->SaveGame[0] = n ? ram : 0; c->SaveGameLen[0] = n; if (chip_final(c)) chip_fill(ram + 8192, 65536 - 8192);	/* work banks 1 to 7 hold anything after power-on */ return n; }
int chip_window(int v) { if (v >> 3 == 20 && v & 7) return v & 7; return v == 0xA0 ? 8 : v == 0xA8 ? 24 : 0; }
int chip_final(const CartInfo *c) { (void)c; return 1; }
#define B(n) void Mapper##n##_Init(CartInfo *)
B(716); B(734); B(740); B(746); B(747); B(753);
static const struct { int m; void (*init)(CartInfo *); } know[] = { {716, Mapper716_Init}, {734, Mapper734_Init}, {740, Mapper740_Init}, {746, Mapper746_Init}, {747, Mapper747_Init}, {753, Mapper753_Init} };
#define KNOWN ((int)(sizeof know / sizeof *know))
int cc_knows(int m) { int i; for (i = 0; i < KNOWN; i++) if (know[i].m == m) return 1; return 0; }
int cc_boot(const cc_host *h, int m, int battery, int b10, uint8_t *prg, uint32_t np, uint8_t *chr, uint32_t nc) {
	int i; for (i = 0; i < KNOWN && know[i].m != m; i++) ; if (i == KNOWN || !np || nc < 8192 || np & (np - 1) || nc & (nc - 1)) return 0;
	host = *h; while (mems) free(mem_[--mems]); memset(&cc_cart, 0, sizeof cc_cart); cc_cart.mapper = m; cc_cart.battery = battery; cc_cart.PRGRamSize = b10 & 15 ? 64 << (b10 & 15) : 0; cc_cart.PRGRamSaveSize = b10 >> 4 ? 64 << (b10 >> 4) : 0;
	cc_set_read(0, 65535, open_r); cc_set_write(0, 65535, open_w); cc_set_read(0x2000, 0x3FFF, port_r); cc_set_write(0x2000, 0x3FFF, port_w); cc_set_read(0x8000, 0xFFFF, cc_cart_read);
	memset(page, 0, sizeof page); memset(page_w, 0, sizeof page_w); memset(chip, 0, sizeof chip); cc_prg_chip(0, prg, np, 0); for (bank8 = 0; bank8 < 32; bank8++) { cc_chrptr[bank8] = chr; cc_chrsize[bank8] = nc; } bank8 = -1; pieces = 0;
	cc_cpu_hook = 0; cc_line_hook = 0; cc_restore = 0; chip_line = 0; m6_bg = 0; m9_spr = 0; cc_chrram = 0; irq_ = 0; host.irq(host.me, 0); memset(cc_ppu, 0, sizeof cc_ppu); cc_scanline = 241;
	chip_stop = 0;	know[i].init(&cc_cart); cc_cart.Power(); chip_common(); memset(snd, 0, sizeof snd); lf = 1; cc_keep(snd, sizeof snd, 0, "NMEM"); cc_keep(&lf, sizeof lf, 0, "NLF "); cc_keep(&irq_, sizeof irq_, 0, "IRQF"); cc_keep(&bank8, sizeof bank8, 0, "BNK8"); return 1;
}
const cc_piece *cc_pieces(int *n) { *n = pieces; return piece; }
void cc_loaded(void) { int b = bank8; bank8 = -1; cc_chr8(b); if (cc_restore) cc_restore(0); host.irq(host.me, irq_ != 0); }
uint8_t *cc_save(uint32_t *n) { *n = cc_cart.SaveGameLen[0]; return cc_cart.SaveGame[0]; }
uint8_t cc_read(uint32_t a, uint8_t bus) { cc_x.DB = bus; return rd_[a](a); }
void cc_write(uint32_t a, uint8_t v) { if ((a & 0xFE00) == 0x5400) snd[a & 511] = v; wr_[a](a, v); }
void cc_console(int line, uint8_t c, uint8_t m, uint8_t fx, uint64_t t) { cc_scanline = line < 0 ? 261 : line; cc_ppu[0] = c; cc_ppu[1] = m; cc_xoffset = fx; cc_time = t; }
void cc_clock(void) { if (cc_cpu_hook) cc_cpu_hook(1); }
void cc_line(int d) { if (chip_line) chip_line(d); }
uint8_t cc_chr_read(uint32_t a) { return cc_chrptr[0][((uint32_t)bank8 << 13 | (a & 8191)) & (cc_chrsize[0] - 1)]; }
uint32_t cc_port(void) { return port; }
uint8_t cc_port_read(uint32_t a) { port = a; return rd_[0x2007](0x2007); }
void cc_port_write(uint32_t a, uint8_t v) { port = a; wr_[0x2007](0x2007, v); }
int cc_tile(int line, int x, uint32_t v, int *pal, uint8_t *p0, uint8_t *p1) { int was = cc_scanline; if (!m6_bg) return 0; cc_scanline = line; m6_addr = v; m6_bg(x, v & 0x3FF, v >> 12 & 7, pal, p0, p1); cc_scanline = was; return 1; }
int cc_sprite(int nth, uint8_t *p0, uint8_t *p1) { return m9_spr ? m9_spr(nth, p0, p1) : 0; }
void cc_sprites_done(int n) { uint8_t q; if (m9_spr) m9_spr(~n, &q, &q); }
int cc_sample(void) {	/* the voices of the cartridge, bit by bit as in the circuit */
	int v, s = 0; for (v = 0; v < 16; v++) { uint8_t *r = snd + 0x180 + 8 * v; uint32_t p = r[2] | r[3] << 8 | (r[4] & 63) << 16, q = (p + (r[0] | r[1] << 8)) & 0x3FFFFF; int w = r[5] & 15, x; r[2] = q; r[3] = q >> 8; r[4] = q >> 16;
		if (w == 15) { if ((p ^ q) >> 17 & 1) lf = lf >> 1 | ((lf ^ lf >> 1) & 1) << 14; x = lf & 1 ? 127 : -128; } else x = (int8_t)snd[w << 5 | q >> 17]; s += x * (r[6] & 63); }
	s >>= 2; return s > 8191 ? 8191 : s < -8192 ? -8192 : s;
}
