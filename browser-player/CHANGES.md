# What I changed in FCEUmm (December 2026, djkaos81)
- `src/ppu.c`, `src/pputile.h`: two hooks, `m6_bg` (the cartridge supplies tile and palette of every 8 x 1 piece) and `m9_spr` (the cartridge supplies patterns of sprites).
- `src/sound.c`, `src/fceu.c`: the cartridge's 16 voices (`src/boards/n8snd.c`) are mixed in; they start when the power is switched on. The loaders for UNIF, NSF and disk files are gone.
- `src/ines.c`, `src/ines.h`: the table of boards holds only mine.
- `src/drivers/libretro/libretro.c`: name and file types. Saved states hold the chips too.
- `libretro-common/file/file_path.c`, `vfs/vfs_implementation.c`: PLAYER_NO_CF leaves out one of Apple's libraries.
- Left out: all other boards, HD packs, disk drive, NSF, UNIF, zlib and tools.
- New: `src/boards/` files named in README.md.
- My boards, compared with the project's own copies: every number a chip keeps is cleared when another game is opened (the project's tools always start one game per program, the player does not); logs for tests are cut to a few entries; the switches for tests are off.
- The polygon chips lose their own program when a game writes over it, as the real chip does (28 December 2026).
