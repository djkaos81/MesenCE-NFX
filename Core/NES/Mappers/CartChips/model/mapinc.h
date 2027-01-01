/* mapinc.h : the small part of FCEUmm's board interface that our chip models were written against, given here by chipglue.c.
   So one and the same model files serve this emulator and the project's test core.  SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CC_MAPINC_H
#define CC_SHIM 1	/* inside Mesen, not FCEUmm */
#define CC_MAPINC_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#ifdef __cplusplus
extern "C" {
#endif
#define LOGS 16
#define FP_FASTAPASS(x)
#define DECLFR(x) uint8_t x(uint32_t A)
#define DECLFW(x) void x(uint32_t A, uint8_t V)
uint32_t cc_port(void);	/* where $2007 points: ppuport.h */
#define PP_ADDR cc_port()
typedef uint8_t (*readfunc)(uint32_t A); typedef void (*writefunc)(uint32_t A, uint8_t V);
typedef struct CartInfo { void (*Power)(void); int mapper, battery, mirror; int PRGRamSize, PRGRamSaveSize; uint8_t *SaveGame[4]; uint32_t SaveGameLen[4]; } CartInfo;
#define iNESCart cc_cart
#define scanline cc_scanline
#define PPU cc_ppu
#define X cc_x
#define XOffset cc_xoffset
#define CHRptr cc_chrptr
#define CHRsize cc_chrsize
#define PPUCHRRAM cc_chrram
#define MapIRQHook cc_cpu_hook
#define GameHBIRQHook cc_line_hook
#define GameStateRestore cc_restore
#define vnapage cc_vnapage
#define SetReadHandler cc_set_read
#define SetWriteHandler cc_set_write
#define GetReadHandler cc_get_read
#define GetWriteHandler cc_get_write
#define SetupCartPRGMapping cc_prg_chip
#define SetupCartCHRMapping cc_chr_chip
#define setprg8r cc_prg8r
#define setprg16 cc_prg16
#define setprg32 cc_prg32
#define setchr8 cc_chr8
#define CartBR cc_cart_read
#define CartBW cc_cart_write
#define AddExState cc_keep
#define X6502_IRQBegin cc_irq_on
#define X6502_IRQEnd cc_irq_off
#define FCEU_gmalloc cc_alloc
#define FCEU_IQEXT 1
#define FCEU_IQEXT2 2
#define MI_V 1
#define setchr2(a, v) ((void)0)	/* only the oldest test boards */
#define setchr2r(c, a, v) ((void)0)
#define RAM cc_norecord	/* test records are off here */
#define timestampbase ((uint64_t)0)
#define timestamp cc_time
extern const uint8_t cc_norecord[256]; extern CartInfo cc_cart; extern int cc_scanline; extern uint8_t cc_ppu[4]; extern struct cc_cpu_ { uint8_t DB; } cc_x; extern uint8_t cc_xoffset;
extern uint8_t *cc_chrptr[32]; extern uint32_t cc_chrsize[32]; extern uint8_t cc_chrram; extern uint8_t *cc_vnapage[4]; extern uint64_t cc_time;
extern void (*cc_cpu_hook)(int cycles), (*cc_line_hook)(void), (*cc_restore)(int version);
void cc_set_read(int32_t a, int32_t b, readfunc f); void cc_set_write(int32_t a, int32_t b, writefunc f); readfunc cc_get_read(int32_t a); writefunc cc_get_write(int32_t a);
void cc_prg_chip(int chip, uint8_t *p, uint32_t size, int ram); void cc_chr_chip(int chip, uint8_t *p, uint32_t size, int ram);
void cc_prg8r(int chip, uint32_t a, uint32_t v); void cc_prg16(uint32_t a, uint32_t v); void cc_prg32(uint32_t a, uint32_t v); void cc_chr8(uint32_t v);
DECLFR(cc_cart_read); DECLFW(cc_cart_write);
void cc_keep(void *v, uint32_t size, int type, const char *name); void cc_irq_on(int w); void cc_irq_off(int w); void *cc_alloc(uint32_t n);
#ifdef __cplusplus
}
#endif
#endif
