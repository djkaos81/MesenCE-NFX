/* nfxnum.h : the six chips of the NFX family by their mapper numbers.  SPDX-License-Identifier: GPL-2.0-or-later
 * All games declare the cartridge's work memory in byte 10 of the header.  Under 716, 734 and 740 a file with 0 there was made for an earlier chip during development. */
#ifndef NFXNUM_H
#define NFXNUM_H
static inline int nfx_public(int m) { return m == 716 || m == 734 || m == 740 || m == 746 || m == 747 || m == 753; }
static inline const char *nfx_refuses(int m, int byte10) { return (m == 716 || m == 734 || m == 740) && !byte10 ? "Old test file. Please use the released game." : 0; }	/* a message for the player, or 0 */
#endif
