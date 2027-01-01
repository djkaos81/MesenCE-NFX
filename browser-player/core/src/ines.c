/* FCE Ultra - NES/Famicom Emulator
 *
 * Copyright notice for this file:
 *  Copyright (C) 1998 BERO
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <compat/strl.h>
#include <file/file_path.h>
#include "fceu-types.h"
#include "x6502.h"
#include "fceu.h"
#include "cart.h"
#include "ppu.h"

#include "ines.h"
#include "boards/nfxnum.h"
#include "unif.h"
#include "state.h"
#include "file.h"
#include "general.h"
#include "fceu-memory.h"
#include "crc32.h"
#include "md5.h"
#include "cheat.h"
#ifdef HAVE_HDPACK
#include "hdpack/hdpack.h"
#endif
#include "vsuni.h"

extern SFORMAT FCEUVSUNI_STATEINFO[];

uint8_t *trainerpoo       = NULL;
uint8_t *ROM              = NULL;
uint8_t *VROM             = NULL;
uint8_t *ExtraNTARAM      = NULL;
uint8_t *MiscROM          = NULL;
iNES_HEADER head        = {0};

CartInfo iNESCart       = {0};

uint32_t ROM_size         = 0;
uint32_t VROM_size        = 0;

static int CHRRAMSize   = -1;

static int iNES_Init(int num);

static DECLFR(TrainerRead) {
	return(trainerpoo[A & 0x1FF]);
}

static void iNES_ExecPower() {
	if (iNESCart.Power)
		iNESCart.Power();

	if (trainerpoo) {
		int x;
		for (x = 0; x < 512; x++) {
			X6502_DMW(0x7000 + x, trainerpoo[x]);
			if (X6502_DMR(0x7000 + x) != trainerpoo[x]) {
				SetReadHandler(0x7000, 0x71FF, TrainerRead);
				break;
			}
		}
	}
}

static void iNES_Free(void) {
	if (ROM) {
		free(ROM);
		ROM = NULL;
	}
	if (VROM) {
		free(VROM);
		VROM = NULL;
	}
	if (trainerpoo) {
		free(trainerpoo);
		trainerpoo = NULL;
	}
	if (ExtraNTARAM) {
		free(ExtraNTARAM);
		ExtraNTARAM = NULL;
	}
	if (MiscROM) {
		free(MiscROM);
		MiscROM = NULL;
	}
}

static void iNESGI(int h) {
	switch (h)
	{
	case GI_RESETM2:
		if (iNESCart.Reset)
			iNESCart.Reset();
		break;
	case GI_POWER:
		iNES_ExecPower();
		break;
	case GI_CLOSE:
		if (iNESCart.Close)
			iNESCart.Close();
		iNES_Free();
		break;
	}
}

struct CRCMATCH {
	uint32_t crc;
	char *name;
};

struct INPSEL {
	uint32_t crc32;
	int input1;
	int input2;
	int inputfc;
};

static void SetInput(void) {
	static struct INPSEL moo[] =
	{
		{0x19b0a9f1,	SI_GAMEPAD,		SI_ZAPPER,		SIFC_NONE		},	/* 6-in-1 (MGC-023)(Unl)[!] */
		{0x29de87af,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Aerobics Studio */
		{0xd89e5a67,	SI_UNSET,		SI_UNSET,		SIFC_ARKANOID	},	/* Arkanoid (J) */
		{0x0f141525,	SI_UNSET,		SI_UNSET,		SIFC_ARKANOID	},	/* Arkanoid 2(J) */
		{0x32fb0583,	SI_UNSET,		SI_ARKANOID,	SIFC_NONE		},	/* Arkanoid(NES) */
		{0x60ad090a,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERA	},	/* Athletic World */
		{0x48ca0ee1,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_BWORLD		},	/* Barcode World */
		{0x4318a2f8,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Barker Bill's Trick Shooting */
		{0x6cca1c1f,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Dai Undoukai */
		{0x24598791,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Duck Hunt */
		{0xd5d6eac4,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Edu (As) */
		{0xe9a7fe9e,	SI_UNSET,		SI_MOUSE,		SIFC_NONE		},	/* Educational Computer 2000 */
		{0x8f7b1669,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* FP BASIC 3.3 by maxzhou88 */
		{0xf7606810,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Family BASIC 2.0A */
		{0x895037bc,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Family BASIC 2.1a */
		{0xb2530afc,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Family BASIC 3.0 */
		{0xea90f3e2,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Family Trainer:  Running Stadium */
		{0xbba58be5,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Family Trainer: Manhattan Police */
		{0x3e58a87e,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Freedom Force */
		{0xd9f45be9,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_QUIZKING	},	/* Gimme a Break ... */
		{0x1545bd13,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_QUIZKING	},	/* Gimme a Break ... 2 */
		{0x4e959173,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Gotcha! - The Sport! */
		{0xbeb8ab01,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Gumshoe */
		{0xff24d794,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Hogan's Alley */
		{0x21f85681,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_HYPERSHOT	},	/* Hyper Olympic (Gentei Ban) */
		{0x980be936,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_HYPERSHOT	},	/* Hyper Olympic */
		{0x915a53a7,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_HYPERSHOT	},	/* Hyper Sports */
		{0x9fae4d46,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_MAHJONG	},	/* Ide Yousuke Meijin no Jissen Mahjong */
		{0x7b44fb2a,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_MAHJONG	},	/* Ide Yousuke Meijin no Jissen Mahjong 2 */
		{0x2f128512,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERA	},	/* Jogging Race */
		{0xbb33196f,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Keyboard Transformer */
		{0x8587ee00,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Keyboard Transformer */
		{0x543ab532,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* LIKO Color Lines */
		{0x368c19a8,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* LIKO Study Cartridge */
		{0x5ee6008e,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Mechanized Attack */
		{0x370ceb65,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Meiro Dai Sakusen */
		{0x3a1694f9,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_4PLAYER	},	/* Nekketsu Kakutou Densetsu */
		{0x9d048ea4,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_OEKAKIDS	},	/* Oeka Kids */
		{0x2a6559a1,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Operation Wolf (J) */
		{0xedc3662b,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Operation Wolf */
		{0x912989dc,	SI_UNSET,		SI_UNSET,		SIFC_FKB		},	/* Playbox BASIC */
		{0x9044550e,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERA	},	/* Rairai Kyonshizu */
		{0xea90f3e2,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Running Stadium */
		{0x851eb9be,	SI_GAMEPAD,		SI_ZAPPER,		SIFC_NONE		},	/* Shooting Range */
		{0x6435c095,	SI_GAMEPAD,		SI_POWERPADB,	SIFC_UNSET		},	/* Short Order/Eggsplode */
		{0xc043a8df,	SI_UNSET,		SI_MOUSE,		SIFC_NONE		},	/* Shu Qi Yu - Shu Xue Xiao Zhuan Yuan (Ch) */
		{0x2cf5db05,	SI_UNSET,		SI_MOUSE,		SIFC_NONE		},	/* Shu Qi Yu - Zhi Li Xiao Zhuan Yuan (Ch) */
		{0xad9c63e2,	SI_GAMEPAD,		SI_UNSET,		SIFC_SHADOW		},	/* Space Shadow */
		{0x61d86167,	SI_GAMEPAD,		SI_POWERPADB,	SIFC_UNSET		},	/* Street Cop */
		{0xabb2f974,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Study and Game 32-in-1 */
		{0x41ef9ac4,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Subor */
		{0x8b265862,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Subor */
		{0x82f1fb96,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Subor 1.0 Russian */
		{0x9f8f200a,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERA	},	/* Super Mogura Tataki!! - Pokkun Moguraa */
		{0xd74b2719,	SI_GAMEPAD,		SI_POWERPADB,	SIFC_UNSET		},	/* Super Team Games */
		{0x74bea652,	SI_GAMEPAD,		SI_ZAPPER,		SIFC_NONE		},	/* Supergun 3-in-1 */
		{0x5e073a1b,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* Supor English (Chinese) */
		{0x589b6b0d,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* SuporV20 */
		{0x41401c6d,	SI_UNSET,		SI_UNSET,		SIFC_SUBORKB	},	/* SuporV40 */
		{0x23d17f5e,	SI_GAMEPAD,		SI_ZAPPER,		SIFC_NONE		},	/* The Lone Ranger */
		{0xc3c0811d,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_OEKAKIDS	},	/* The two "Oeka Kids" games */
		{0xde8fd935,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* To the Earth */
		{0x47232739,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_TOPRIDER	},	/* Top Rider */
		{0x8a12a7d9,	SI_GAMEPAD,		SI_GAMEPAD,		SIFC_FTRAINERB	},	/* Totsugeki Fuuun Takeshi Jou */
		{0xb8b9aca3,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Wild Gunman */
		{0x5112dc21,	SI_UNSET,		SI_ZAPPER,		SIFC_NONE		},	/* Wild Gunman */
		{0xaf4010ea,	SI_GAMEPAD,		SI_POWERPADB,	SIFC_UNSET		},	/* World Class Track Meet */
		{0xd26efd78,	SI_GAMEPAD,		SI_ZAPPER,		SIFC_NONE		},	/* Super Mario Bros. + Duck Hunt */
		{0xb3cc4d26,	SI_GAMEPAD,		SI_UNSET,		SIFC_SHADOW		},	/* 2-in-1 Uzi Lightgun (MGC-002) */

		{0x00000000,	SI_UNSET,		SI_UNSET,		SIFC_UNSET		}
	};
	int x = 0;

	switch(head.ExpDevice) {
		case 0x03: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_4PLAYER;   break;
		case 0x08: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_ZAPPER;    GameInfo->inputfc =SIFC_NONE;      break;
		case 0x0A: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_SHADOW;    break;
		case 0x0B: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_POWERPADB; GameInfo->inputfc =SIFC_NONE;      break;
		case 0x0C: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_POWERPADB; GameInfo->inputfc =SIFC_NONE;      break;
		case 0x0D: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_FTRAINERA; break;
		case 0x0E: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_FTRAINERB; break;
		case 0x0F: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_ARKANOID;  GameInfo->inputfc =SIFC_NONE;      break;
		case 0x10: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_ARKANOID;  break;
		case 0x12: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_HYPERSHOT; break;
		case 0x15: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_MAHJONG;   break;
		case 0x16: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_QUIZKING;  break;
		case 0x17: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_OEKAKIDS;  break;
		case 0x18: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_BWORLD;    break;
		case 0x1A: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_FTRAINERA; break;
		case 0x1B: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_TOPRIDER;  break;
		case 0x23: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_FKB;       break;
		case 0x24: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_PEC586KB;  break;
		case 0x26: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_SUBORKB;   break;
		case 0x27: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_MOUSE;     GameInfo->inputfc =SIFC_SUBORKB;   break;
		case 0x28: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_SUBORKB;   break;
		case 0x2A: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_ZAPPER;    GameInfo->inputfc =SIFC_NONE;      break; /* Emulate "multicart" simply as "Zapper" */
		case 0x36: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_SUBORKB;   break;
		case 0x40: GameInfo->input[0] =SI_GAMEPAD; GameInfo->input[1] =SI_GAMEPAD;   GameInfo->inputfc =SIFC_SUBORKB;   break;
		default:
			while (moo[x].input1 >= 0 || moo[x].input2 >= 0 || moo[x].inputfc >= 0) {
				if (moo[x].crc32 == iNESCart.CRC32) {
					GameInfo->input[0] = moo[x].input1;
					GameInfo->input[1] = moo[x].input2;
					GameInfo->inputfc = moo[x].inputfc;
					break;
				}
				x++;
			}
	}
}

#define INESB_INCOMPLETE  1
#define INESB_CORRUPT     2
#define INESB_HACKED      4

struct BADINF {
	uint64_t md5partial;
	uint8_t *name;
	uint32_t type;
};

static struct BADINF BadROMImages[] =
{
	#include "ines-bad.h"
};

static void CheckBad(uint64_t md5partial)
{
	int32_t x = 0;
	while (BadROMImages[x].name)
   {
		if (BadROMImages[x].md5partial == md5partial)
      {
         FCEU_PrintError("The copy game you have loaded, \"%s\", is bad, and will not work properly in FCE Ultra.", BadROMImages[x].name);
         return;
      }
		x++;
	}
}

struct CHINF {
	uint32_t crc32;
	int32_t mapper;
	int32_t submapper;
	int32_t mirror;
	int32_t battery;
	int32_t prgram;  /* ines2 prgram format */
	int32_t chrram;  /* ines2 chrram format */
	int32_t region;
	int32_t extra;
};

static void CheckHInfo(void)
{
#define DEFAULT (-1)
#define NOEXTRA (-1)

   /* used for mirroring special overrides */
#define MI_4      2 /* forced 4-screen mirroring */
#define DFAULT8   8 /* anything but hard-wired (4-screen) mirroring, mapper-controlled */

   /* tv system/region */
#define PAL       1
#define MULTI     2
#define DENDY     3

   static struct CHINF moo[] =
   {
#include "ines-correct.h"
   };
   int32_t tofix = 0, x;
   uint64_t partialmd5 = 0;
   int32_t current_mapper = 0;
   int32_t cur_mirr = 0;

   for (x = 0; x < 8; x++)
      partialmd5 |= (uint64_t)iNESCart.MD5[15 - x] << (x * 8);
   CheckBad(partialmd5);

   x = 0;
   do {
      if (moo[x].crc32 == iNESCart.CRC32) {
         if (moo[x].mapper >= 0) {
            if (moo[x].extra >= 0 && moo[x].extra == 0x800 && VROM_size) {
               VROM_size = 0;
               iNESCart.CHRRomSize = 0;
               free(VROM);
               VROM = NULL;
               tofix |= 8;
            }
            if (iNESCart.mapper != (moo[x].mapper & 0xFFF)) {
               tofix |= 1;
               current_mapper = iNESCart.mapper;
               iNESCart.mapper = moo[x].mapper & 0xFFF;
            }
         }
         if (moo[x].submapper >= 0) {
            iNESCart.iNES2 = 1;
            if (moo[x].submapper != iNESCart.submapper) {
               iNESCart.submapper = moo[x].submapper;
            }
         }
         if (moo[x].mirror >= 0) {
            cur_mirr = iNESCart.mirror;
            if (moo[x].mirror == 8) {
               if (iNESCart.mirror == 2) {	/* Anything but hard-wired(four screen). */
                  tofix |= 2;
                  iNESCart.mirror = 0;
               }
            } else if (iNESCart.mirror != moo[x].mirror) {
               if (iNESCart.mirror != (moo[x].mirror & ~4))
                  if ((moo[x].mirror & ~4) <= 2)	/* Don't complain if one-screen mirroring
                                                      needs to be set(the iNES header can't
                                                      hold this information).
                                                      */
                     tofix |= 2;
               iNESCart.mirror = moo[x].mirror;
            }
         }
         if (moo[x].battery >= 0) {
            if (!(head.ROM_type & 2) && (moo[x].battery != 0)) {
               tofix |= 4;
               head.ROM_type |= 2;
            }
         }
         if (moo[x].region >= 0) {
            if (iNESCart.region != moo[x].region) {
               tofix |= 16;
               iNESCart.region = moo[x].region;
            }
         }

         if (moo[x].prgram >= 0) {
            tofix |= 32;
            iNESCart.iNES2 = 1;
            iNESCart.PRGRamSize = (moo[x].prgram & 0x0F) ? (64 << ((moo[x].prgram >> 0) & 0xF)) : 0;
            iNESCart.PRGRamSaveSize = (moo[x].prgram & 0xF0) ? (64 << ((moo[x].prgram >> 4) & 0xF)) : 0;
         }

         if (moo[x].chrram >= 0) {
            tofix |= 32;
            iNESCart.iNES2 = 1;
            iNESCart.CHRRamSize = (moo[x].chrram & 0x0F) ? (64 << ((moo[x].chrram >> 0) & 0xF)) : 0;
            iNESCart.CHRRamSaveSize = (moo[x].chrram & 0xF0) ? (64 << ((moo[x].chrram >> 4) & 0xF)) : 0;
         }

         break;
      }
      x++;
   } while (moo[x].mirror >= 0 || moo[x].mapper >= 0);

   /* Games that use these iNES mappers tend to have the four-screen bit set
      when it should not be.
      */
   if ((iNESCart.mapper == 118 || iNESCart.mapper == 24 || iNESCart.mapper == 26) && (iNESCart.mirror == 2)) {
      iNESCart.mirror = 0;
      tofix |= 2;
   }

   /* Four-screen mirroring implicitly set. */
   if (iNESCart.mapper == 99)
      iNESCart.mirror = 2;

   if (tofix) {
      char gigastr[768];
      char fragment[256];
      size_t pos;

      /* Each piece appends to the running buffer rather than (as the
       * previous code did) clobbering the same suffix from a fixed
       * offset captured once at the start. We format into a small
       * stack buffer with sprintf (the format strings have known
       * bounded output), then strlcat into gigastr. This avoids
       * relying on snprintf being available, which it isn't on
       * pre-MSVC2015 toolchains unless the compat/compat_snprintf
       * shim is linked in (and some build configurations -
       * STATIC_LINKING=1 in particular - omit it). */
      pos = strlcpy(gigastr, " The iNES header contains incorrect information.  For now, the information will be corrected in RAM. ", sizeof(gigastr));
      if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;

      if (tofix & 1) {
         sprintf(fragment, "Current mapper # is %d. The mapper number should be set to %d. ",
               current_mapper, iNESCart.mapper);
         pos += strlcpy(gigastr + pos, fragment, sizeof(gigastr) - pos);
         if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
      }
      if (tofix & 2) {
         uint8_t *mstr[3] = { (uint8_t*)"Horizontal", (uint8_t*)"Vertical", (uint8_t*)"Four-screen" };
         sprintf(fragment, "Current mirroring is %s. Mirroring should be set to \"%s\". ",
               mstr[cur_mirr & 3], mstr[iNESCart.mirror & 3]);
         pos += strlcpy(gigastr + pos, fragment, sizeof(gigastr) - pos);
         if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
      }
      if (tofix & 4) {
         pos += strlcpy(gigastr + pos, "The battery-backed bit should be set.  ", sizeof(gigastr) - pos);
         if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
      }
      if (tofix & 8) {
         pos += strlcpy(gigastr + pos, "This game should not have any CHR ROM.  ", sizeof(gigastr) - pos);
         if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
      }
      if (tofix & 16) {
         uint8_t *rstr[4] = { (uint8_t*)"NTSC", (uint8_t*)"PAL", (uint8_t*)"Multi", (uint8_t*)"Dendy" };
         sprintf(fragment, "This game should run with \"%s\" timings.",
               rstr[iNESCart.region]);
         pos += strlcpy(gigastr + pos, fragment, sizeof(gigastr) - pos);
         if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
      }
      if (tofix & 32) {
         unsigned PRGRAM = iNESCart.PRGRamSize + iNESCart.PRGRamSaveSize;
         unsigned CHRRAM = iNESCart.CHRRamSize + iNESCart.CHRRamSaveSize;
         if (PRGRAM || CHRRAM) {
            if (iNESCart.PRGRamSaveSize == 0)
               sprintf(fragment, "workram: %d KB, ", PRGRAM / 1024);
            else if (iNESCart.PRGRamSize == 0)
               sprintf(fragment, "saveram: %d KB, ", PRGRAM / 1024);
            else
               sprintf(fragment, "workram: %d KB (%dKB battery-backed), ", PRGRAM / 1024, iNESCart.PRGRamSaveSize / 1024);
            pos += strlcpy(gigastr + pos, fragment, sizeof(gigastr) - pos);
            if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
            sprintf(fragment, "chrram: %d KB.", (CHRRAM + iNESCart.CHRRamSaveSize) / 1024);
            pos += strlcpy(gigastr + pos, fragment, sizeof(gigastr) - pos);
            if (pos >= sizeof(gigastr)) pos = sizeof(gigastr) - 1;
         }
      }
      strlcpy(gigastr + pos, "\n", sizeof(gigastr) - pos);
      FCEU_printf("%s\n", gigastr);
   }

#undef DEFAULT
#undef NOEXTRA
#undef DFAULT8
#undef MI_4
#undef PAL
#undef DENDY
}

typedef struct {
	int32_t mapper;
	void (*init)(CartInfo *);
} NewMI;

typedef struct {
	uint8_t *name;
	int32_t number;
	void (*init)(CartInfo *);
} BMAPPINGLocal;

#define INES_BOARD_BEGIN()  static BMAPPINGLocal bmap[] = {
#define INES_BOARD_END()    { (uint8_t*)"", 0, NULL} };
#define INES_BOARD(a, b, c) { (uint8_t*)a, b, c },

INES_BOARD_BEGIN()
	INES_BOARD( "NX-RAY: Brinehold", 716, Mapper716_Init )
	INES_BOARD( "NX-3D: Headland Grand Prix, Cinder Gate", 734, Mapper734_Init )
	INES_BOARD( "NX-3DZ: Vertex Duel, Lantern Lake", 740, Mapper740_Init )
	INES_BOARD( "NX-SS: Coast to Neon", 746, Mapper746_Init )
	INES_BOARD( "NX-2D: Brasswing", 747, Mapper747_Init )
	INES_BOARD( "NX-FPS: Foundry Blast", 753, Mapper753_Init )
INES_BOARD_END()

static uint32_t iNES_get_mapper_id(void)
{
	/* If byte 7 AND $0C = $08, and the size taking into account byte 9 does not exceed the actual size of the ROM image, then NES 2.0.
	 * If byte 7 AND $0C = $00, and bytes 12-15 are all 0, then iNES.
	 * Otherwise, archaic iNES. - nesdev*/
	uint32_t ret;
	switch (head.ROM_type2 & 0x0C) {
	case 0x08:	/* header version is NES 2.0 */
		ret = (((uint32_t)head.ROM_type3 << 8) & 0xF00) | (head.ROM_type2 & 0xF0) | (head.ROM_type >> 4);
		break;
	case 0x00:	/* header version is iNES */
		ret = (head.ROM_type2 & 0xF0) | (head.ROM_type >> 4);
		break;
	default:	/* any other value is Archaic iNes, byte 7-15 not used */
		ret = (head.ROM_type >> 4);
		break;
	}
	return ret;
}

static void iNES_read_header_info(void) {
   ROM_size           = head.ROM_size;
   VROM_size          = head.VROM_size;
   iNESCart.mirror    = (head.ROM_type & 8) ? 2 : (head.ROM_type & 1);
   iNESCart.battery   = (head.ROM_type & 2) ? 1 : 0;
   iNESCart.mapper    = iNES_get_mapper_id();
   iNESCart.iNES2     = (head.ROM_type2 & 0x0C) == 0x08;

   if (iNESCart.iNES2) {
      ROM_size           |= ((head.upper_PRG_CHR_size >> 0) & 0xF) << 8;
      VROM_size          |= ((head.upper_PRG_CHR_size >> 4) & 0xF) << 8;	
      iNESCart.submapper = (head.ROM_type3 >> 4) & 0x0F;
      iNESCart.region    = head.Region & 3;
      if ((head.ROM_type2 & 3) == 3)
         iNESCart.consoleType = head.VS_hardware & 0x0F;
      if (head.PRGRAM_size & 0x0F) iNESCart.PRGRamSize     = 64 << ((head.PRGRAM_size >> 0) & 0x0F);
      if (head.PRGRAM_size & 0xF0) iNESCart.PRGRamSaveSize = 64 << ((head.PRGRAM_size >> 4) & 0x0F);
      if (head.CHRRAM_size & 0x0F) iNESCart.CHRRamSize     = 64 << ((head.CHRRAM_size >> 0) & 0x0F);
      if (head.CHRRAM_size & 0xF0) iNESCart.CHRRamSaveSize = 64 << ((head.CHRRAM_size >> 4) & 0x0F);
      /* iNES 2.0 exponent encoding: when the 12-bit count >= 0xF00, the byte
       * encodes (multiplier * 2^exponent) where exponent = byte>>2 (0..63) and
       * multiplier = (byte&3)*2+1. Cap exponent so the result stays well
       * within uint32_t (and a sane size); otherwise pow(2, 63) overflows
       * uint32_t implicitly with undefined results, and downstream uppow2()
       * truncates back to a small allocation, leading to a heap overflow on
       * the subsequent fread. Cap at 30 so the maximum is 7 << 30 = ~7 GiB
       * which still fits in uint32_t (truncated to ~3 GiB) but is far above
       * any real cart and gets caught by sane validation. We additionally
       * clamp the final value to a safe ceiling. */
      {
         uint32_t exp_prg = head.ROM_size >> 2;
         uint32_t exp_chr = head.VROM_size >> 2;
         uint32_t prg, chr;
         if (exp_prg > 30) exp_prg = 30;
         if (exp_chr > 30) exp_chr = 30;
         prg = ROM_size  >= 0xF00 ? ((uint32_t)1 << exp_prg) * ((head.ROM_size  & 3) * 2 + 1) : (ROM_size  * 0x4000);
         chr = VROM_size >= 0xF00 ? ((uint32_t)1 << exp_chr) * ((head.VROM_size & 3) * 2 + 1) : (VROM_size * 0x2000);
         /* Cap below 2 GiB so the value fits comfortably in the
          * downstream int PRGRomSize / CHRRomSize fields without
          * going negative, and so uppow2 returns a finite power-of-two
          * within int range. Anything larger is bogus anyway. */
         if (prg > 0x40000000u) prg = 0x40000000u;
         if (chr > 0x40000000u) chr = 0x40000000u;
         iNESCart.PRGRomSize = (int)prg;
         iNESCart.CHRRomSize = (int)chr;
         ROM_size  = (prg + 0x3FFF) / 0x4000;
         VROM_size = (chr + 0x1FFF) / 0x2000;
      }
      iNESCart.miscROMNumber =head.MiscRoms;
      if (iNESCart.miscROMNumber) {
         /* Compute miscROMSize as int64_t to avoid silent wraparound when
          * the (attacker-controlled) PRGRomSize / CHRRomSize fields
          * exceed the file size. Reject negative or absurdly large
          * results rather than passing a wrapped value to malloc. */
         int64_t misc = (int64_t)iNESCart.totalFileSize
                    - 16
                    - ((head.ROM_type & 4) ? 512 : 0)
                    - (int64_t)iNESCart.PRGRomSize
                    - (int64_t)iNESCart.CHRRomSize;
         if (misc <= 0 || misc > 0x8000000)	/* > 128 MiB is suspect */
            iNESCart.miscROMSize = 0;
         else
            iNESCart.miscROMSize = (int)misc;
      } else {
         iNESCart.miscROMSize = 0;
      }
   } else {
      iNESCart.submapper = iNESCart.miscROMNumber = iNESCart.miscROMSize = 0;
      /* 256 banks do not fit the header's byte. */
      if (!ROM_size && iNESCart.totalFileSize >= 16 + 256 * 0x4000)
         ROM_size = 256;
      iNESCart.PRGRomSize =ROM_size*0x4000;
      iNESCart.CHRRomSize =VROM_size*0x2000;
   }
}

static int iNES_LoadFile(const char *name, FCEUFILE *fp)
{
   const char *tv_region[] = { "NTSC", "PAL", "Multi-region", "Dendy" };
   struct md5_context md5;
#ifdef DEBUG
   char* mappername        = NULL;
   uint32_t mappertest       = 0;
#endif
   uint64_t filesize         = FCEU_fgetsize(fp); /* size of file including header */
   uint64_t romSize          = 0;                 /* size of PRG + CHR rom */
   /* used for malloc and cart mapping */
   uint32_t rom_size_pow2    = 0;
   uint32_t vrom_size_pow2   = 0;
   uint32_t rom_chip         = 0;
   uint32_t got              = 0;

   if (FCEU_fread(&head, 1, 16, fp) != 16)
      return 0;

   if (memcmp(&head, "NES\x1a", 4))
   {
      FCEU_PrintError("Not an iNES file!\n");
      return 0;
   }

   memset(&iNESCart, 0, sizeof(iNESCart));

   if (!memcmp((char*)(&head) + 0x7, "DiskDude", 8))
      memset((char*)(&head) + 0x7, 0, 0x9);

   if (!memcmp((char*)(&head) + 0x7, "demiforce", 9))
      memset((char*)(&head) + 0x7, 0, 0x9);

   if (!memcmp((char*)(&head) + 0xA, "Ni03", 4))
   {
      if (!memcmp((char*)(&head) + 0x7, "Dis", 3))
         memset((char*)(&head) + 0x7, 0, 0x9);
      else
         memset((char*)(&head) + 0xA, 0, 0x6);
   }

   iNESCart.totalFileSize =filesize;
   iNES_read_header_info();

   if (!ROM_size)
      ROM_size = 256;

   filesize -= 16; /* remove header size from total size */

   /* Trainer */
   if (head.ROM_type & 4)
   {
      trainerpoo = (uint8_t*)FCEU_gmalloc(512);
      if (!trainerpoo)
         return 0;
      if (FCEU_fread(trainerpoo, 1, 512, fp) != 512)
         FCEU_PrintError(" Trainer block truncated; remaining bytes left zero.\n");
      filesize -= 512;
   }

   /* Reject a header that claims no PRG ROM at all. iNES_read_header_info
    * applies "ROM_size = 256" on the legacy path when the byte is zero, but
    * the iNES 2.0 path can yield PRGRomSize == 0 from a malformed exponent
    * encoding. Without PRG bytes, there is nothing to execute and uppow2(0)
    * returns 0, which would feed FCEU_malloc(0) (implementation-defined)
    * and downstream cart-mapping arithmetic. */
   if (iNESCart.PRGRomSize <= 0)
   {
      FCEU_PrintError(" Header reports zero PRG ROM size; refusing to load.\n");
      return 0;
   }

   /* Cast to uint64_t before adding to avoid signed int overflow when both
    * sizes approach the per-side cap of 0x40000000 set by
    * iNES_read_header_info. The result feeds the file-length sanity prints
    * as well as later signed/unsigned comparisons. */
   romSize = (uint64_t)iNESCart.PRGRomSize + (uint64_t)iNESCart.CHRRomSize;

   if (romSize > filesize)
   {
      FCEU_PrintError(" File length is too short to contain all data reported from header by %llu\n", (unsigned long long)(romSize - filesize));
   }
   else if (romSize < filesize)
      FCEU_PrintError(" File contains %llu bytes of unused data\n", (unsigned long long)(filesize - romSize));

   /* The boards count in banks of 16 KiB of PRG and 8 KiB of CHR. */
   rom_chip      = uppow2(iNESCart.PRGRomSize);
   rom_size_pow2 = rom_chip < 0x4000 ? 0x4000 : rom_chip;

   if ((ROM = FCEU_ReadChip(fp, iNESCart.PRGRomSize, rom_size_pow2, &got)) == NULL)
      return 0;
   if (got != (uint32_t)iNESCart.PRGRomSize)
      FCEU_PrintError(" PRG ROM block truncated; remaining bytes left as 0xFF (open bus).\n");
   RepeatChip(ROM, rom_chip, rom_size_pow2);

   if (iNESCart.CHRRomSize) {
      rom_chip       = uppow2(iNESCart.CHRRomSize);
      vrom_size_pow2 = rom_chip < 0x2000 ? 0x2000 : rom_chip;

      if ((VROM = FCEU_ReadChip(fp, iNESCart.CHRRomSize, vrom_size_pow2, &got)) == NULL)
         return 0;
      if (got != (uint32_t)iNESCart.CHRRomSize)
         FCEU_PrintError(" CHR ROM block truncated; remaining bytes left as 0xFF.\n");
      RepeatChip(VROM, rom_chip, vrom_size_pow2);
   }

   if (iNESCart.miscROMSize) {
	   MiscROM =(uint8_t*) FCEU_malloc(iNESCart.miscROMSize);
	   if (!MiscROM)
		   return 0;
	   if (FCEU_fread(MiscROM, 1, iNESCart.miscROMSize, fp) != (size_t)iNESCart.miscROMSize)
		   FCEU_PrintError(" Misc ROM block truncated; remaining bytes left zero.\n");
   }

   iNESCart.PRGCRC32   = CalcCRC32(0, ROM, iNESCart.PRGRomSize);
   iNESCart.CHRCRC32   = CalcCRC32(0, VROM, iNESCart.CHRRomSize);
   iNESCart.CRC32      = CalcCRC32(iNESCart.PRGCRC32, VROM, iNESCart.CHRRomSize);

   md5_starts(&md5);
   md5_update(&md5, ROM, iNESCart.PRGRomSize);
   if (iNESCart.CHRRomSize)
      md5_update(&md5, VROM, iNESCart.CHRRomSize);
   md5_finish(&md5, iNESCart.MD5);

   memcpy(&GameInfo->MD5, &iNESCart.MD5, sizeof(iNESCart.MD5));

#ifdef DEBUG
   mappername = "Not Listed";

   for (mappertest = 0; mappertest < (sizeof bmap / sizeof bmap[0]) - 1; mappertest++)
   {
      if (bmap[mappertest].number == iNESCart.mapper)
      {
         mappername = (char*)bmap[mappertest].name;
         break;
      }
   }
#endif

   /* The name of the file alone: folders are often named after regions. */
   if (iNESCart.iNES2 == 0 && name) {
      name = path_basename(name);
      if (strstr(name, "(E)") || strstr(name, "(e)") ||
            strstr(name, "(Europe)") || strstr(name, "(PAL)") ||
            strstr(name, "(F)") || strstr(name, "(f)") ||
            strstr(name, "(G)") || strstr(name, "(g)") ||
            strstr(name, "(I)") || strstr(name, "(i)") ||
            strstr(name, "(S)") || strstr(name, "(s)") ||
            strstr(name, "(France)") || strstr(name, "(Germany)") ||
            strstr(name, "(Italy)") || strstr(name, "(Spain)") ||
            strstr(name, "(Sweden)") || strstr(name, "(Sw)") ||
            strstr(name, "(Australia)") || strstr(name, "(A)") ||
            strstr(name, "(a)")) {
         iNESCart.region = 1;
      }
   }

#ifdef DEBUG
   FCEU_printf(" PRG-ROM CRC32:  0x%08X\n", iNESCart.PRGCRC32);
   FCEU_printf(" PRG+CHR CRC32:  0x%08X\n", iNESCart.CRC32);
   FCEU_printf(" PRG+CHR MD5:    0x%s\n", md5_asciistr(iNESCart.MD5));
   FCEU_printf(" PRG-ROM:  %6d KiB\n", iNESCart.PRGRomSize >> 10);
   FCEU_printf(" CHR-ROM:  %6d KiB\n", iNESCart.CHRRomSize >> 10);
   FCEU_printf(" Mapper #: %3d\n", iNESCart.mapper);
   FCEU_printf(" Mapper name: %s\n", mappername);
   FCEU_printf(" Mirroring: %s\n", iNESCart.mirror == 2 ? "None (Four-screen)" : iNESCart.mirror ? "Vertical" : "Horizontal");
   FCEU_printf(" Battery: %s\n", (head.ROM_type & 2) ? "Yes" : "No");
   FCEU_printf(" System: %s\n", tv_region[iNESCart.region]);
   FCEU_printf(" Trained: %s\n", (head.ROM_type & 4) ? "Yes" : "No");

   if (iNESCart.iNES2)
   {
      unsigned PRGRAM = iNESCart.PRGRamSize + iNESCart.PRGRamSaveSize;
      unsigned CHRRAM = iNESCart.CHRRamSize + iNESCart.CHRRamSaveSize;

      FCEU_printf(" NES 2.0 extended iNES.\n");
      FCEU_printf(" Sub Mapper #: %3d\n", iNESCart.submapper);
      if (PRGRAM || CHRRAM)
      {
         if (head.ROM_type & 0x02)
         {
            FCEU_printf(" PRG RAM: %d KB (%d KB battery-backed)\n", PRGRAM / 1024, iNESCart.PRGRamSaveSize / 1024);
            FCEU_printf(" CHR RAM: %d KB (%d KB battery-backed)\n", CHRRAM / 1024, iNESCart.CHRRamSaveSize / 1024);
         }
         else
         {
            FCEU_printf(" PRG RAM: %d KB\n", PRGRAM / 1024);
            FCEU_printf(" CHR RAM: %d KB\n", CHRRAM / 1024);
         }
      }		
   }
#endif

   ResetCartMapping();
   ResetExState(0, 0);

   SetupCartPRGMapping(0, ROM, rom_size_pow2, 0);

   SetInput();
   
   if (iNESCart.iNES2 < 1)
      CheckHInfo();

   {
      int x;
      uint64_t partialmd5 = 0;
      int mapper    = iNESCart.mapper;
      int mirroring = iNESCart.mirror;

      for (x = 0; x < 8; x++)
         partialmd5 |= (uint64_t)iNESCart.MD5[7 - x] << (x * 8);

      FCEU_VSUniCheck(partialmd5, &mapper, &mirroring);

      if ((mapper != iNESCart.mapper) || (mirroring != iNESCart.mirror))
      {
         FCEU_PrintError("\n");
         FCEU_PrintError(" Incorrect VS-Unisystem header information!\n");
         if (mapper != iNESCart.mapper)
            FCEU_PrintError(" Mapper:    %d\n", mapper);
         if (mirroring != iNESCart.mirror)
            FCEU_PrintError(" Mirroring: %s\n",
                  (mirroring == 2) ? "None (Four-screen)" : mirroring ? "Vertical" : "Horizontal");
         iNESCart.mapper = mapper;
         iNESCart.mirror = mirroring;
      }
   }

   /* Must remain here because above functions might change value of
    * VROM_size and free(VROM).
    */
   if (VROM_size)
      SetupCartCHRMapping(0, VROM, vrom_size_pow2, 0);

   if (iNESCart.mirror == 2)
   {
      ExtraNTARAM = (uint8_t*)FCEU_gmalloc(2048);
      if (!ExtraNTARAM)
         return 0;
      SetupCartMirroring(4, 1, ExtraNTARAM);
   }
   else if (iNESCart.mirror >= 0x10)
      SetupCartMirroring(2 + (iNESCart.mirror & 1), 1, 0);
   else
      SetupCartMirroring(iNESCart.mirror & 1, (iNESCart.mirror & 4) >> 2, 0);

   iNESCart.battery = (head.ROM_type & 2) ? 1 : 0;

   {
      const char *why = nfx_refuses(iNESCart.mapper, iNESCart.iNES2 ? head.PRGRAM_size : 0);
      if (why) {
         FCEU_PrintError("%s", why);
         return 0;
      }
   }

   if (!iNES_Init(iNESCart.mapper))
   {
      FCEU_printf("\n");
      FCEU_PrintError(" iNES mapper #%d is not supported at all.\n",
            iNESCart.mapper);
      return 0;
   }
   FCEU_CartFindSave(&iNESCart);

   GameInterface = iNESGI;

   /* 0: RP2C02 ("NTSC NES")
    * 1: RP2C07 ("Licensed PAL NES")
    * 2: Multiple-region
    * 3: UMC 6527P ("Dendy") */
   if (iNESCart.region == 3)
      dendy = 1;
   FCEUI_SetVidSystem((iNESCart.region == 1) ? 1 : 0);

   return 1;
}

int iNESLoad(const char *name, FCEUFILE *fp)
{
   if (iNES_LoadFile(name, fp))
      return 1;
   /* Leave nothing for the next file, not even the trainer. */
   ResetExState(0, 0);
   iNES_Free();
   return 0;
}

static int iNES_Init(int num) {
	BMAPPINGLocal *tmp = bmap;

	CHRRAMSize = -1;

	if (GameInfo->type == GIT_VSUNI)
		AddExState(FCEUVSUNI_STATEINFO, ~0, 0, 0);

	while (tmp->init) {
		if (num == tmp->number) {
			UNIFchrrama = 0;	/* need here for compatibility with UNIF mapper code */
			if (!VROM_size) {
				if (iNESCart.iNES2) {
					CHRRAMSize = iNESCart.CHRRamSize + iNESCart.CHRRamSaveSize;
					if (CHRRAMSize == 0) CHRRAMSize = iNESCart.CHRRamSize = 8 * 8192;
				} else {
					switch (num) {	/* FIXME, mapper or game data base with the board parameters and ROM/RAM sizes */
					case 13:  CHRRAMSize = 16 * 1024; break;
					case 6:
					case 28:
					case 29:
					case 30:
					case 45:
					case 96:
					case 513: CHRRAMSize = 32 * 1024; break;
					case 176: CHRRAMSize = 128 * 1024; break;
					case 268: CHRRAMSize = 256 * 1024; break;
					default:  CHRRAMSize = 8 * 1024; break;
					}
					iNESCart.CHRRamSize = CHRRAMSize;
				}
				if (CHRRAMSize > 0) { /* TODO: CHR-RAM are sometimes handled in mappers e.g. MMC1 using submapper 1/2/4 and CHR-RAM can be zero here */
					if ((VROM = (uint8_t*)malloc(CHRRAMSize)) == NULL) return 0;
#ifdef HAVE_HDPACK
					/* HD packs key replacement tiles and conditions by
					 * CHR tile data and are authored against Mesen,
					 * whose RAM power-on default is all zeros. Tiles a
					 * game never writes must stay all-zero (invisible,
					 * colour 0) rather than taking the RAM-state fill
					 * pattern, which turns them into solid colour-3
					 * blocks that no pack entry matches. */
					if (HDNes_PackLoaded())
						memset(VROM, 0, CHRRAMSize);
					else
#endif
					{
					/* Seed the deterministic memory PRNG from the cart's
					 * PRG CRC32 so the same ROM always produces the same
					 * initial CHR-RAM contents but different ROMs differ.
					 * iNESCart.PRGCRC32 was set above. */
					FCEU_MemoryRand_Reseed(iNESCart.PRGCRC32);
					FCEU_MemoryRand(VROM, CHRRAMSize);
					}
					UNIFchrrama = VROM;
					SetupCartCHRMapping(0, VROM, CHRRAMSize, 1);
					AddExState(VROM, CHRRAMSize, 0, "CHRR");
					/* FCEU_printf(" CHR-RAM:  %3d KiB\n", CHRRAMSize / 1024); */
				}
			}
			/* The board or the VS System tables can also set four-screen. */
			if (iNESCart.mirror == 2)
				AddExState(ExtraNTARAM, 2048, 0, "EXNR");
			{	/* nothing of the game before may stay */
				extern void (*m6_bg)(int x, int cell, int fine, int *at, uint8_t *p0, uint8_t *p1); extern int (*m9_spr)(int nth, uint8_t *p0, uint8_t *p1);
				extern void (*chip_line)(int drawing); m6_bg = 0; m9_spr = 0; MapIRQHook = 0; chip_line = 0; { extern void (*chip_stop)(void); chip_stop = 0; }
			}
			tmp->init(&iNESCart);
			return 1;
		}
		tmp++;
	}
	return 0;
}
