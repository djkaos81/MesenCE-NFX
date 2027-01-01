/* sector.h : the exact model of the sector engine's mapper (hdl/mapper_m15.v) as a library, version 1.  SPDX-License-Identifier: GPL-3.0-or-later
 * It takes the same register writes and the same picture memory as the chip and returns what the chip puts on the wires.  C99, no other library, one engine in a process.
 * Checked against the simulated chip by tests/sector.sh: every tile, every sprite pattern and every checksum.
 *
 * The whole picture at once:            line by line, as an emulator needs it (light and tables may change between lines):
 *   sector_write(...); ...                sector_begin();                       after the last line of the console's picture
 *   sector_picture(colours, 0);           for (y = 0; y < 208; y++) sector_line(y);   line y while the console shows line y - 1
 *                                         sector_end();                                */
#ifndef SECTOR_H
#define SECTOR_H
#include <stdint.h>
#define SECTOR_VERSION 1
#define SECTOR_LINES 208
typedef struct {
    uint8_t cell[SECTOR_LINES][32][3];      /* background: palette 0-3, low and high pattern byte of every tile of every line */
    uint8_t spr[SECTOR_LINES][8][2], sprx[SECTOR_LINES][8], sprn[SECTOR_LINES];     /* patterns the chip supplies to the 8 x 16 sprites with table 0 on this line, in the order of the list; the column of 8 dots each belongs to; how many (line 0: none) */
    uint16_t sum;                           /* checksum as in $5F28/29, if the console reads exactly these sprites */
    int walls, lost, reads, slowest, late, figures_cut, holes, deep;      /* deep: walls waiting on the way down the tree (of the NEXT picture); over 22 the chip goes wrong, see tests/depth.js; of the list shown: walls, walls without room; walls read for the NEXT picture; clocks of the slowest line (3,175 are there), lines over that, figure rows cut by lack of time, dots no wall covered below the horizon */
    unsigned seen;                          /* bit n: record n of the 12 figures had a dot before the walls in this picture; $5F2B and $5F3B when sector_seen = 1 (chip with M19_SEEN) */
} sector_out;
extern sector_out sector; extern int sector_kind, sector_seen, sector_lines, sector_short;      /* sector_short 1: the final chip, build 5 (185.RBF): bit 3 of $5F10, and the cure under roofs */
int  sector_height(void);                            /* lines of the picture now: 208, or 192 after bit 3 of $5F10 */
void sector_reset(uint8_t *chr, uint32_t size);      /* picture memory, 512 KB; it is read while the engine works, so later changes count */
void sector_write(unsigned a, uint8_t v);            /* $5F10 to $5F18 */
uint8_t sector_read(unsigned a);                     /* $5F00 to $5F2A */
int  sector_begin(void);                             /* 1: the numbers sent last are shown now, 0: the picture before is shown again */
void sector_line(int y);
void sector_end(void);
void sector_keep(void);                              /* player: names all of it for a saved state */
int  sector_picture(uint8_t *codes, uint8_t *depth); /* all of it; 256 x 208 codes, palette * 4 + dot 0-3 for the background, 16 + 0-3 where a sprite dot lies over it; depth: 1/distance, 8 bits; both may be 0 */
#endif
