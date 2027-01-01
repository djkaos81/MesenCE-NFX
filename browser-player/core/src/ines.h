/* FCE Ultra - NES/Famicom Emulator
 *
 * Copyright notice for this file:
 *  Copyright (C) 1998 Bero
 *  Copyright (C) 2002 Xodnizel
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#ifndef _FCEU_INES_H
#define _FCEU_INES_H

#include "file.h"

typedef struct {
	char ID[4];		/*NES^Z*/
	uint8_t ROM_size;
	uint8_t VROM_size;
	uint8_t ROM_type;
	uint8_t ROM_type2;
	uint8_t ROM_type3;
	uint8_t upper_PRG_CHR_size;
	uint8_t PRGRAM_size;
	uint8_t CHRRAM_size;
	uint8_t Region;
	uint8_t VS_hardware;
	uint8_t MiscRoms;
	uint8_t ExpDevice;
} iNES_HEADER;

extern uint8_t *trainerpoo;
extern uint8_t *ROM;
extern uint8_t *VROM;
extern uint8_t *MiscROM;
extern uint32_t ROM_size;		/* prg size in 16K chunks */
extern uint32_t VROM_size;	/* chr size in 8K chunks */
extern uint32_t MiscROM_size;
extern iNES_HEADER head;

void NSFVRC6_Init(void);
void NSFMMC5_Init(void);
void NSFAY_Init(void);
void NSFN106_Init(void);
void NSFVRC7_Init(void);

void Mapper716_Init(CartInfo *);
void Mapper734_Init(CartInfo *);
void Mapper741_Init(CartInfo *);
void Mapper740_Init(CartInfo *);
void Mapper743_Init(CartInfo *);
void Mapper746_Init(CartInfo *);
void Mapper747_Init(CartInfo *);
void Mapper748_Init(CartInfo *);
void Mapper749_Init(CartInfo *);
void Mapper761_Init(CartInfo *);
void Mapper764_Init(CartInfo *);
void Mapper751_Init(CartInfo *);
void Mapper753_Init(CartInfo *);
void Mapper755_Init(CartInfo *);


void INX_007T_Init(CartInfo* info); /* Mapper 470 */

int iNESLoad(const char *name, FCEUFILE *fp);

#endif
