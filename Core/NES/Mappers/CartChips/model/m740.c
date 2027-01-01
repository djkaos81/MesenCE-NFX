/* Mapper 740, NX-3DZ. GPL-2.0-or-later */
#define KIND_ 40
#define INIT_ Mapper740_Init
#include "m16chip.h"
uint16_t m16_mask[256]; uint8_t m16_ram[65536]; int m16_bad = 0;	/* for tests. bad: 1 run too long, 2 write to closed work RAM, 4 mask in use overwritten */
