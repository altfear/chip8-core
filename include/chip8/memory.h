#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "chip8/types.h"

bool c8i_init_memory(Chip8Memory *chip8);

#endif
