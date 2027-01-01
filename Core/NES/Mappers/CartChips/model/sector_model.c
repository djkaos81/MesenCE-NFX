/* sector.c : see sector.h.  The arithmetic is engine/unit.c itself; this file only gives it the chip's memories and the order of the chip's work.  SPDX-License-Identifier: GPL-3.0-or-later */
#define SECTOR
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wparentheses"
#include <string.h>
#include "sector.h"
#ifndef FORCED                                                           /* 64: black lines in every picture, for tests with recorded games */
#define FORCED 0
#endif
int sector_short = 0;                                                    /* 1: the final chip, 185.RBF */
#include "sector_unit.h"
#define short_ P[62]                                                     /* bit 3 of $5F10 ends the picture after line 191; the finder still thinks of 208 lines.  In two free places of P, so that saved states keep their size */
#define short_r P[61]
int sector_height(void) { return short_ ? 192 : SECTOR_LINES; }
sector_out sector; int sector_lines = 0;                                                  /* 1: a chip with black lines (bit 11 of word 76), 175.RBF */
int sector_kind = 19;                                /* an emulator that also plays files for 170.RBF or 179.RBF sets 15 or 17 */
static u8 *chr; static u32 chrmask; static u32 word[2][128]; static u8 pairs[256], lamp[1024]; static u16 colour[512], sh_[512];
static int bank_, on_, on_r, ready_, tab_, ix_, waits; static u8 shift[4], pic_, again_, late_, lines_; static u16 sum_; static int16_t calc_[4]; static u8 calc_low;
/* what the finder leaves for the line unit: the list and the heights it was made with */
typedef struct { Wall w[128]; i32 n, lost, d[64], k[64], r[64], s[64]; } Ready; static Ready next_, now_;
static void keep(Ready *q) { memcpy(q->w, vis, sizeof q->w); q->n = vn; q->lost = P[LOST]; memcpy(q->d, hd, sizeof hd); memcpy(q->k, hk, sizeof hk); memcpy(q->r, rh, sizeof rh); memcpy(q->s, rs, sizeof rs); }
static void show(const Ready *q) { memcpy(vis, q->w, sizeof q->w); vn = q->n; memcpy(hd, q->d, sizeof hd); memcpy(hk, q->k, sizeof hk); memcpy(rh, q->r, sizeof rh); memcpy(rs, q->s, sizeof rs); }
static i32 sx(u32 v, int bits) { return (i32)(v << (32 - bits)) >> (32 - bits); }
/* one wall of the level: ten words of 16 bits in picture memory */
static const Node *fetch(i32 p) {
    static Node q; u32 w[10]; static const u8 far[5] = {5, 6, 7, 37, 38};       /* walls 1,024 to 1,535 lie in what the others leave free of every 2 KB */
    for (int k = 0; k < 10; k++) { u32 a = 1u << 18 | (u32)(p < 1024 ? p >> 3 : (p - 1024) >> 2) << 11 | (p < 1024 ? (p & 7) << 3 | k >> 1 : (p & 3) << 3 | far[k >> 1]) << 4 | (k & 1) << 3; w[k] = chr[a & chrmask] | (u32)chr[(a | 1024) & chrmask] << 8; }
    q.ax = sx(w[0], 16); q.az = sx(w[1], 16); q.bx = sx(w[2], 16); q.bz = w[3] & 32767; q.f = w[4] >> 6 | (w[3] >> 15) << 10; q.n = q.f + 1 + (w[4] >> 5 & 1); q.oct = w[4] >> 2 & 7; q.vert = w[4] >> 1 & 1; q.solid = w[4] & 1;
    q.h[0] = w[5] >> 10; q.h[3] = w[5] >> 4 & 63; q.h[1] = w[6] >> 10; q.h[4] = w[6] >> 4 & 63; q.h[2] = w[7] >> 10; q.h[5] = w[7] >> 4 & 63; q.off = (w[6] >> 3 & 1) << 4 | (w[5] & 15); q.mid = w[6] >> 2 & 1; q.sec = 256 + 2 * ((w[6] & 3) << 4 | (w[7] & 15));
    q.t[0] = w[8] >> 11; q.t[1] = w[8] >> 6 & 31; q.t[4] = w[8] >> 1 & 31; q.t[6] = w[8] & 1; q.t[2] = w[9] >> 11; q.t[3] = w[9] >> 6 & 31; q.t[5] = w[9] >> 1 & 31; q.t[7] = w[9] & 1; return &q;
}
static const u8 *runs_of(i32 place, i32 row) { static u8 b[8]; for (int k = 0; k < 8; k++) b[k] = chr[((u32)(place >> 5) << 11 | (k & 1) << 10 | (place & 31) << 5 | k >> 1 << 3 | row) & chrmask]; return b; }
void sector_reset(uint8_t *memory, uint32_t size) {
    chr = memory; chrmask = size - 1; init(); memset(word, 0, sizeof word); memset(&next_, 0, sizeof next_); memset(&now_, 0, sizeof now_); memset(&sector, 0, sizeof sector); memset(P, 0, sizeof P); memset(H, 0, sizeof H); memset(dyn, 0, sizeof dyn); memset(tex, 0, sizeof tex); memset(grid, 0, sizeof grid); for (int i = 0; i < 64; i++) mat[i] = 128;       /* memory of the chip that nothing has written holds 0: ramp 0, change 0 */ memset(cols, 0, sizeof cols); memset(shtab, 0, sizeof shtab); memset(pairs, 0, sizeof pairs); memset(lamp, 0, sizeof lamp); memset(colour, 0, sizeof colour); memset(sh_, 0, sizeof sh_); vn = 0;
    bank_ = on_ = on_r = ready_ = tab_ = ix_ = waits = 0; pic_ = again_ = late_ = lines_ = 0; sum_ = 0; P[CAP] = 128; P[GUARD] = P[LIGHT] = P[FOG] = P[TEXON] = P[WINDOW] = 1; P[TB] = 5; P[48] = 28672; P[NN] = 1;
}
static void put(int t, int i, u32 v) {
    switch (t) {
    case 0: word[!bank_][i & 127] = v >> 14; return;
    case 1: i &= 1023; lamp[i] = v >> 24 & 15; for (int k = 0; k < 4; k++) grid[((i >> 5) + (k & 2) * 16) << 6 | ((i & 31) + (k & 1) * 32)] = lamp[i]; return;
    case 2: i &= 511; v = v >> 23; if (i < 64) mat[i] = (u16)((v >> 5) << 8 | (sx(v & 31, 5) + 128)); else if (i > 255) cols[i >> 4 & 15][i & 15] = (u16)v; return;
    case 3: shtab[i & 511] = (u16)(v >> 23); return;
    case 4: i &= 63; for (int k = 0; k < 4; k++) { u32 b = v >> 8 * k & 255; pair[i][k][0] = b >> 4; pair[i][k][1] = b & 3; pair[i][k][2] = b >> 2 & 3; } return;
    case 5: v >>= 24; i &= 4095; if (i & 2048) for (int q = 0; q < 4; q++) tex[8 | (i >> 8 & 7)][(i >> 3 & 31) * 32 + (i & 7) * 4 + q] = v >> 2 * q & 3; else if (!(i & 1536)) for (int q = 0; q < 16; q++) tex[i >> 6 & 7][((i >> 2 & 15) + (q >> 3) * 16) * 32 + (i & 3) * 4 + (q & 3) + (q >> 2 & 1) * 16] = v >> 2 * (q & 3) & 3; return;
    }
}
void sector_write(unsigned a, uint8_t v) {
    switch (a & 63) {
    case 0x10: on_r = v & 1; short_r = sector_short && v & 8; return; case 0x12: tab_ = v & 7; return; case 0x13: ix_ = (ix_ & 0xF00) | v; return; case 0x14: ix_ = (ix_ & 255) | (v & 15) << 8; return;
    case 0x15: case 0x16: memmove(shift, shift + 1, 3); shift[3] = v; if ((a & 63) == 0x16) { put(tab_, ix_, shift[0] | shift[1] << 8 | shift[2] << 16 | (u32)shift[3] << 24); ix_ = (ix_ + 1) & 4095; } return;
    case 0x20: case 0x22: case 0x24: case 0x26: calc_low = v; return; case 0x21: case 0x23: case 0x25: case 0x27: calc_[(a & 7) >> 1] = (int16_t)(v << 8 | calc_low); return;
    case 0x17: ready_ = 1; return; case 0x18: again_ = late_ = 0; return;
    }
}
int sector_seen = 0;
uint8_t sector_read(unsigned a) {
    if ((a & 60) == 0x2C) return (u32)((i32)calc_[0] * calc_[1] - (i32)calc_[2] * calc_[3]) >> 8 * (a & 3);        /* the calculator: A * B - C * D */
    switch (a & 63) {
    case 0: return 'M'; case 1: return sector_kind; case 2: return 1; case 3: return sector_seen ? 3 : 2; case 0x10: return ready_ << 7 | on_; case 0x20: return now_.n; case 0x21: return now_.lost > 255 ? 255 : now_.lost; case 0x22: return pic_; case 0x23: return late_; case 0x24: return again_;
    case 0x28: return sum_ & 255; case 0x29: return sum_ >> 8; case 0x2A: return lines_; case 0x2B: return sector_seen ? rec_seen & 255 : 0; case 0x3B: return sector_seen ? rec_seen >> 8 & 15 : 0;
    }
    return 0;
}
/* the camera of the line unit: words 0 to 12 */
static void eye(const u32 *w) {
    P[EX] = w[64] & 16383; P[EZ] = w[65] & 16383; P[EY] = sx(w[66] & 8191, 13); P[ROOF] = w[66] >> 13; P[Y0] = sx(w[67] & 1023, 10); i32 f = w[67] >> 10 & 15; for (int i = 0; i < 16; i++) flow[i] = f && i == f; DX = sx(w[68] | (w[70] & 31) << 18, 23); DZ = sx(w[69] | (w[70] >> 5 & 31) << 18, 23); SX = sx(w[71] & 32767, 15); SZ = sx(w[72] & 32767, 15);
    P[FOG0] = w[73] & 63; P[OX] = w[73] >> 6 & 63; P[OZ] = w[73] >> 12; P[YAW] = w[74] & 1023; P[FARL] = w[74] >> 10 & 31; P[ANIM] = w[75] & 511; P[FLASH] = sx(w[75] >> 9 & 63, 6); P[PULSE] = sx(w[76] & 15, 4); P[STYLE] = w[76] >> 5 & (sector_lines ? 127 : 63) | FORCED;
}
int sector_begin(void) {
    if (!on_) { on_ = on_r; if (!on_) return 0; } else if (!on_r) { on_ = 0; return 0; }
    int fresh = ready_ && waits == 0; if (waits) waits--; if (!fresh) { if (again_ < 255) again_++; }
    else {
        const u32 *w; ready_ = 0; bank_ ^= 1; w = word[bank_]; now_ = next_; next_ = (Ready){0};
        /* the finder: heights and camera of the picture after this one */
        for (int i = 0; i < 32; i++) { int k = i + (w[76] >> 4 & 1) * 32; H[k] = sx(w[96 + i] >> 5, 13); dyn[k] = w[96 + i] & 1; }
        P[Y0] = sx(w[80] & 1023, 10); P[SMALL] = w[81] & 1023; P[EX] = sx(w[86], 18); P[EZ] = sx(w[87], 18); P[EY] = sx(w[88], 18) >> 5; P[FX] = P[RZ] = -sx(w[89], 18); P[RX] = sx(w[90], 18); P[FZ] = -P[RX]; SX = sx(w[91], 18); SZ = sx(w[92], 18); DX = sx(w[93], 18) * 32; DZ = sx(w[94], 18) * 32;
        P[STYLE] = w[76] >> 5 & (sector_lines ? 127 : 63) | FORCED; front(); keep(&next_); sector.reads = P[FETCH]; sector.deep = P[DEEP]; waits = P[FETCH] / (short_r ? 870 : 950);      /* the finder reads only in lines the chip draws */
    }
    show(&now_); eye(word[bank_]); memcpy(runl, word[bank_], 64 * sizeof(i32)); P[MISSING] = P[MOST] = P[LINE] = P[PLOST] = P[PLINE] = P[LATE] = 0; return fresh;
}
void sector_line(int y) {
    if (y == 1) short_ = short_r;      /* the chip takes it between two pictures; the first lines are the same in both */
    if (!on_ || y < 0 || y >= sector_height()) return; if (y == 0) rec_seen = 0; line(y);
    u32 w = runl[48 + ((y - 1) >> 4 & 15)]; int n = 0; if (y) for (int k = 0; k < 2; k++, w >>= 9) for (u32 i = 0; i < (w >> 5 & 15); i++) if (n < 8) sector.sprx[y][n++] = (w & 31) + i & 31; sector.sprn[y] = n;
    w = runl[48 + ((y - 1) >> 4 & 15)];
    for (int X = 0; X < 32; X++) {
        const u16 *s = shade + y * 256 + X * 8; i32 c[4] = {0}; int in = y && ((u32)(X - (w & 31)) < (w >> 5 & 15) || (u32)(X - (w >> 9 & 31)) < (w >> 14 & 15));
        for (int i = 0; i < 8; i++) if (!in || s[i] >> 6 != 5) for (int p = 0; p < 4; p++) c[p] += pair[shtab[s[i]] & 63][p][0];
        int a = c[1] < c[0], b = 2 + (c[3] < c[2]), k = c[b] < c[a] ? b : a, lo = 0, hi = 0, q0 = 0, q1 = 0;
        for (int i = 0; i < 8; i++) {
            int v; if (in && s[i] >> 6 == 5) { int d = (i + y & 1) ? s[i] >> 2 & 3 : s[i] & 3; q0 |= (d & 1) << (7 - i); q1 |= d >> 1 << (7 - i); v = 0; } else { i32 t = shtab[s[i]]; const u8 *u = pair[t & 63][k]; v = B8[(y & 3) * 4 + (i & 3)] < t >> 6 ? u[2] : u[1]; }
            lo |= (v & 1) << (7 - i); hi |= v >> 1 << (7 - i);
        }
        sector.cell[y][X][0] = k; sector.cell[y][X][1] = lo; sector.cell[y][X][2] = hi; for (int j = 0; j < n; j++) if (sector.sprx[y][j] == X) { sector.spr[y][j][0] = q0; sector.spr[y][j][1] = q1; }
    }
}
void sector_end(void) {
    u16 s = 0; pic_++; sector.seen = rec_seen; if (!on_) return;
    #define ADD(v) s = (u16)((s << 1 | s >> 15) + (v))
    for (int y = 0; y < sector_height(); y++) { for (int x = 0; x < 32; x++) for (int k = 0; k < 3; k++) ADD(sector.cell[y][x][k]); if (y + 1 < sector_height()) for (int k = 0; k < sector.sprn[y + 1]; k++) { ADD(sector.spr[y + 1][k][0]); ADD(sector.spr[y + 1][k][1]); } }
    sector.sum = sum_ = s; lines_ = 240; sector.walls = now_.n; sector.lost = now_.lost; sector.slowest = P[LINE]; sector.late = P[LATE]; sector.figures_cut = P[PLOST]; sector.holes = P[MISSING]; late_ = late_ + P[LATE] > 255 ? 255 : late_ + P[LATE];
}
int sector_picture(uint8_t *codes, uint8_t *depth) {
    int f = sector_begin(); for (int y = 0; y < SECTOR_LINES; y++) sector_line(y); sector_end();
    if (codes) for (int y = 0; y < SECTOR_LINES; y++) { for (int x = 0; x < 256; x++) { const u8 *c = sector.cell[y][x >> 3]; int b = 7 - (x & 7); codes[y * 256 + x] = c[0] << 2 | (c[2] >> b & 1) << 1 | (c[1] >> b & 1); } for (int k = 0; k < sector.sprn[y]; k++) for (int i = 0; i < 8; i++) { int v = (sector.spr[y][k][1] >> (7 - i) & 1) << 1 | (sector.spr[y][k][0] >> (7 - i) & 1); if (v) codes[y * 256 + sector.sprx[y][k] * 8 + i] = 16 + v; } }
    if (depth) for (int i = 0; i < 256 * SECTOR_LINES; i++) { i32 e = enc((i64)izb[i] << 6); depth[i] = e >> 8; }
    return f;
}

/* everything the chip holds between two pictures; the wall lists, because the list for the next picture is made one picture ahead */
#include "mapinc.h"
#include "chipstate.h"
void sector_keep(void) {
    KEEP("SWRD", word); KEEP("SLMP", lamp); KEEP("SPRS", pair); KEEP("STEX", tex); KEEP("SGRD", grid); KEEP("SMAT", mat); KEEP("SCOL", cols); KEEP("SSHT", shtab); KEEP("SHGT", H); KEEP("SDYN", dyn); KEEP("SFLW", flow); KEEP("SRUN", runl); KEEP("SPAR", P);
    KEEP("SNXT", next_); KEEP("SNOW", now_); KEEP("SVIS", vis); KEEP("SVN ", vn); KEEP("SHD ", hd); KEEP("SHK ", hk); KEEP("SRH ", rh); KEEP("SRS ", rs); KEEP("SOUT", sector);
    KEEP("SBNK", bank_); KEEP("SON ", on_); KEEP("SONR", on_r); KEEP("SRDY", ready_); KEEP("STAB", tab_); KEEP("SIX ", ix_); KEEP("SWAI", waits); KEEP("SSHI", shift); KEEP("SPIC", pic_); KEEP("SAGN", again_); KEEP("SLAT", late_); KEEP("SLIN", lines_); KEEP("SSUM", sum_); KEEP("SCAL", calc_); KEEP("SCLO", calc_low); KEEP("SSEE", rec_seen);
    KEEP("SDX ", DX); KEEP("SDZ ", DZ); KEEP("SSX ", SX); KEEP("SSZ ", SZ);
}
