#ifndef LOGS
#define LOGS 16	/* length of the test records; 1 << 20 in the build for checkers (Makefile, testcore) */
#endif
#include "../fceu-types.h"
#include "../x6502.h"
#include "../fceu.h"
#include "../ppu.h"
#include "../fceu-memory.h"
#include "../sound.h"
#include "../state.h"
#include "../cart.h"
#include "../cheat.h"
#include "../unif.h"
#include "../ines.h"
#include <string.h>
