/* n8snd.c: the cartridge's sound (16 wavetable voices, snd_wt.v with V=16, VB=4, NOISE=1) inside FCEUmm.
   Works with every board of the project (mappers 700 to 767) that listens at $5400-$55FF: n8snd_power() is called at the end of
   PowerNES and puts itself in front of the board's own write handler, so no board has to know about it.
   The numbers are those of the circuit: one 512-byte memory holds waveforms and voices, the phases included; a sample every 256
   clocks of 50 MHz; one noise register for all voices; the sum cut to 14 bits.  Level: see README.md.   GPL-2.0-or-later */
#include <string.h>
#include "fceu.h"
#include "fceu-types.h"
#include "x6502.h"
#include "cart.h"
#include "sound.h"
#include "chipstate.h"

#define WIN 0x5400
int n8snd_on = 0;                       /* 1: this ROM's board has the sound window */
int n8snd_gain = 256, n8snd_console = 256;   /* loudness of the two halves, 256 = as on the console; 0 leaves one out (for separate tracks) */
int n8snd_mask = 0xFFFF;                /* voices that are heard */
uint8_t n8snd_mem[512];                 /* the circuit's memory */
int n8snd_writes = 0;                   /* writes to the window since power-on */
int n8snd_clipped = 0;                  /* samples cut by the limiter */
int n8snd_peak[17];                     /* largest amount of each voice, and of the sum, before the limiter, in 14-bit units; the caller may clear it */
/* every write to the sound registers of console and cartridge: cycle << 24 | address << 8 | value */
#ifdef TESTCORE
#define LOGMAX (1 << 22)	/* the checkers read every write */
#else
#define LOGMAX (1 << 4)
#endif
int n8snd_logn = 0; uint64_t n8snd_log[LOGMAX];
/* exact samples, 195,312.5 a second, signed, for comparisons with the circuit; the caller gives the memory */
int16_t *n8snd_cap = 0; int n8snd_capn = 0, n8snd_capmax = 0;

static uint32_t lf = 1; static int out = 0; static uint32_t at = 0;     /* at: how much of the present sample is over, in 1/11 clocks of 50 MHz scaled as below */
/* a processor cycle lasts 50,000,000 * 11 / 19,687,500 = 1760/63 clocks (27.937); a sample 256 clocks = 16128/63 */
#define CYC 1760
#define SMP 16128
static writefunc old_[0x200], olda[0x18];

static int sample(void) {
	int v, s = 0;
	for (v = 0; v < 16; v++) {
		uint8_t *r = n8snd_mem + 0x180 + 8 * v; uint32_t p = r[2] | r[3] << 8 | (r[4] & 63) << 16, q = (p + (r[0] | r[1] << 8)) & 0x3FFFFF; int w = r[5] & 15, x, a;
		r[2] = q; r[3] = q >> 8; r[4] = q >> 16;
		if (w == 15) { if ((p ^ q) >> 17 & 1) lf = lf >> 1 | ((lf ^ lf >> 1) & 1) << 14; x = lf & 1 ? 127 : -128; }
		else x = (int8_t)n8snd_mem[w << 5 | q >> 17];
		if (!(n8snd_mask >> v & 1)) continue;
		x *= r[6] & 63; a = x < 0 ? -x : x; if (a >> 2 > n8snd_peak[v]) n8snd_peak[v] = a >> 2; s += x;
	}
	s >>= 2; v = s < 0 ? -s : s; if (v > n8snd_peak[16]) n8snd_peak[16] = v;
	if (s > 8191) { s = 8191; n8snd_clipped++; } if (s < -8192) { s = -8192; n8snd_clipped++; }
	if (n8snd_cap && n8snd_capn < n8snd_capmax) n8snd_cap[n8snd_capn++] = s;
	return s;
}
static uint32_t done = 0;               /* cycles of this picture that are already in buf */
static int32_t buf[40000];
/* runs the circuit up to a cycle of this picture */
static void upto(uint32_t t) {
	if (t > 40000) t = 40000;
	for (; done < t; done++) {
		if (at + CYC < SMP) { at += CYC; buf[done] = out * CYC; }
		else { uint32_t a = SMP - at; int32_t o = out * (int)a; out = sample(); at = CYC - a; buf[done] = o + out * (int)at; }
	}
}
static void note(uint32_t A, uint8_t V) { if (n8snd_logn < LOGMAX) n8snd_log[n8snd_logn++] = (uint64_t)(timestampbase + timestamp) << 24 | (A & 0xFFFF) << 8 | V; }
static DECLFW(wr) { upto(sound_timestamp); note(A, V); n8snd_mem[A & 511] = V; n8snd_writes++; if (old_[A & 511]) old_[A & 511](A, V); }
static DECLFW(wra) { note(A, V); if (olda[A & 31]) olda[A & 31](A, V); }

/* one voice step at volume 64 and wave peak 128 (2,048 units of the 14-bit sum) is .0905 of the console's mixer, where a pulse at volume 15 is .1494 = 2,438 units of WaveHi */
#define UNIT 1476.5
extern CartInfo iNESCart; static int32_t rest = 0; static int rested = 0;
void n8snd_mix(int32_t *w, int32_t n) {
	int32_t i; const float k = (float)(UNIT / 2048 / CYC * n8snd_gain / 256);
	if (iNESCart.mapper >= 700 && iNESCart.mapper <= 767) { if (!rested) { rest = w[0]; rested = 1; } for (i = 0; i < n; i++) w[i] -= rest; }	/* the console was on before the film begins: without this the high-pass turns its resting level into a thump */
	if (n8snd_console != 256) for (i = 0; i < n; i++) w[i] = w[i] * n8snd_console / 256;
	if (!n8snd_on) return;
	upto(n); for (i = 0; i < n; i++) { float x = buf[i] * k; w[i] += (int32_t)(x < 0 ? x - .5f : x + .5f); }
	done = 0;
}
void n8snd_power(void) {
	int i; n8snd_on = 0; rested = 0; n8snd_logn = n8snd_writes = n8snd_clipped = n8snd_capn = 0; done = 0; at = 0; out = 0; lf = 1; memset(n8snd_mem, 0, sizeof n8snd_mem); memset(n8snd_peak, 0, sizeof n8snd_peak);
	KEEP("NMEM", n8snd_mem); KEEP("NLF ", lf); KEEP("NOUT", out); KEEP("NAT ", at); KEEP("NRST", rest); KEEP("NRSD", rested); KEEP("NDON", done);
	if (iNESCart.mapper < 700 || iNESCart.mapper > 767) return;
	for (i = 0; i < 0x18; i++) if (i != 0x14 && i != 0x16) { olda[i] = GetWriteHandler(0x4000 + i); SetWriteHandler(0x4000 + i, 0x4000 + i, wra); }
	if (GetWriteHandler(WIN) == GetWriteHandler(0x4020)) return;       /* the board has no sound window */
	n8snd_on = 1; for (i = 0; i < 0x200; i++) { old_[i] = GetWriteHandler(WIN + i); SetWriteHandler(WIN + i, WIN + i, wr); }
	if (FSettings.soundq < 1) FCEUI_SetSoundQuality(1);                /* only the exact mixer can take the voices in */
}
/* contents of the circuit's memory when it starts. A freshly loaded FPGA file begins with zeros (the usual case); this is for tests of programs that rely on it; call after loading, before the first picture */
void n8snd_fill(uint32_t seed) { int i; uint32_t r = seed * 2654435761u | 1; if (seed >= 0xFFFFFF00u) { memset(n8snd_mem, seed & 255, 512); return; } for (i = 0; i < 512; i++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; n8snd_mem[i] = r >> 9; } }
