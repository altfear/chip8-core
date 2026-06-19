#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include <zlib.h>

#include "chip8/types.h"

bool c8i_init_memory(Chip8Memory *chip8);
bool load_rom(Chip8Memory *chip8, const char *filename);
bool verify_memory_crc32(const Chip8Memory *chip8, uint32_t hash);
uint32_t get_rom_crc32(const Chip8Memory *memory);

#endif
