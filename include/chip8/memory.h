#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include <zlib.h>

#include "chip8/types.h"

bool c8i_init_memory(Chip8Memory *chip8);

#endif
