#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <zlib.h>

#include "chip8/types.h"

bool c8i_init_memory(Chip8Memory *chip8);

uint32_t c8i_crc32(const uint8_t *data_ptr, size_t data_size);

#endif
