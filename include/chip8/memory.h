#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <zlib.h>

#define MEMORY_SIZE 4096
#define STACK_SIZE 16
#define NUM_VAR_REG 16
#define ROM_START_ADDR 0x200
#define FONT_START_ADDR 0x50

typedef struct {
  uint16_t pc;
  uint16_t i;
  uint16_t stack[STACK_SIZE];
  uint8_t sp;
  uint8_t dtimer;
  uint8_t stimer;
  uint8_t v[NUM_VAR_REG];
  uint8_t memory[MEMORY_SIZE];
  size_t rom_size;
} Chip8;

bool init_memory(Chip8 *chip8);
bool load_rom(Chip8 *chip8, const char *filename);
bool verify_memory_crc32(Chip8 *chip8, uint32_t hash);

#endif
