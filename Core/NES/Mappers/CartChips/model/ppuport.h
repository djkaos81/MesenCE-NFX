/* ppuport.h : $2007 on NX-FPS:
 *   w_chr_a = {run ? vb : cb[5:0], ...};  chr_wr = (... || cb[6] && write) && !run;      vb = $5F38, cb = $5F39 (bit 7 of the byte lets writing through), run = the console is fetching a picture
 * So outside the 240 lines, or with the screen off, EVERY access through $2007 goes to the block in $5F39, also when its top bit is 0; the pictures always come from the block in $5F38.
 * Polygon chips with pages: w_chr_a = run || ppu_a[13] ? n_chr_a : {cb[5:0], ...}: the same, but the picture always comes from the first 8 KB: PP_VIS is 0.
 * The line before the first one counts as outside here, in the chip as inside.  PP_VIS, PP_LOW: the board's copies of the two registers.  GPL-2.0-or-later */
static readfunc pp_r; static writefunc pp_w;
static int pp_run(void) { return (PPU[1] & 0x18) && scanline < 240; }
/* The chips take the first read of picture memory below $2000 for the beginning of a picture; that ends when nothing was read for 128 clocks of 50 MHz (reg idle and wire run in mapper_m13.v,
 * mapper_m9_keep.v, mapper_m19.v and fd_cart.v).  So with the screen off a second access less than 5 cycles after such a read (lda $2007, lda $2007) goes to the block of the picture, $5F38, and a
 * write is lost.  Found by V1 with HEADTRY1, 30 December 2026 (HDL simulated). */
#include "chipstate.h"
#ifndef PP_ADDR
extern uint32_t RefreshAddr;
#define PP_ADDR RefreshAddr
#endif
static uint64_t pp_last; static int pp_begun;
static int pp_soon(int reads) { uint64_t now = timestampbase + timestamp; int low = (PP_ADDR & 0x3FFF) < 0x2000, soon = pp_begun && now - pp_last < 5; if (!soon) pp_begun = 0; if (reads) { pp_last = now; if (low) pp_begun = 1; } if (soon && low) chip_note(CN_READ, 1); return soon; }
static DECLFR(pp_rd) { uint8_t r; int run = pp_run(); if (!run) run = pp_soon(1); setchr8(run ? PP_VIS & 63 : PP_LOW & 63); PPUCHRRAM = 0; r = pp_r(A); setchr8(PP_VIS & 63); PPUCHRRAM = 0; return r; }
static DECLFW(pp_wr) { int run = pp_run(); if (!run) run = pp_soon(0); setchr8(run ? PP_VIS & 63 : PP_LOW & 63); PPUCHRRAM = !run && (PP_LOW & 0x80) ? 0xFF : 0; pp_w(A, V); setchr8(PP_VIS & 63); PPUCHRRAM = 0; }
static void pp_install(void) { int a; if (GetReadHandler(0x2007) != pp_rd) { pp_r = GetReadHandler(0x2007); pp_w = GetWriteHandler(0x2007); } for (a = 0x2007; a < 0x4000; a += 8) { SetReadHandler(a, a, pp_rd); SetWriteHandler(a, a, pp_wr); } setchr8(PP_VIS & 63); PPUCHRRAM = 0; }
