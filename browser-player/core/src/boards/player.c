/* player.c: what the emulator's other parts (disk drive, NSF player, UNIF loader, MMC5) would have supplied.  This program plays only the
   cartridges with our own chips, so those parts are left out.  SPDX-License-Identifier: GPL-2.0-or-later */
#include "mapinc.h"
uint8_t m9_bank; uint32_t m9_time[64];	/* counters of the test builds */
CartInfo UNIFCart; uint8_t *UNIFchrrama = 0; uint32_t WRAMSize = 0;
void MMC5_hb(int l) { (void)l; }
void DrawNSF(uint8_t *b) { (void)b; }
void DoNSFFrame(void) { }
void FCEU_FDSInsert(int o) { (void)o; }
void FCEU_FDSEject(void) { }
void FCEU_FDSSelect(void) { }
uint8_t *FDSROM_ptr(void) { return 0; }
uint32_t FDSROM_size(void) { return 0; }
#include "chipstate.h"
#ifdef TESTCORE	/* make core CFLAGS=-DTESTCORE: for the project's checkers; the save memory can be asked for even without the battery mark, and the work memory filled by chance */
uint8_t *any_save; void rg_fill(uint32_t s) { uint32_t i, r = s * 2654435761u | 1; if (!s) return; for (i = 0; i < 2048; i++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; RAM[i] = r >> 9; } }
#endif
int chip_saves(CartInfo *info, uint8_t *ram) {
#ifdef TESTCORE
	any_save = ram;
#endif
	int n = !info->battery ? 0 : info->PRGRamSaveSize > 65536 ? 65536 : info->PRGRamSaveSize > 0 ? info->PRGRamSaveSize : 8192;
	info->SaveGame[0] = n ? ram : 0; info->SaveGameLen[0] = n; chip_fill(ram + 8192, 65536 - 8192);	/* work banks 1 to 7 hold anything after power-on */
	return n;
}
int chip_window(int v) { if (v >> 3 == 20 && v & 7) return v & 7; return v == 0xA0 ? 8 : v == 0xA8 ? 24 : 0; }
int chip_final(const CartInfo *info) { (void)info; return 1; }
