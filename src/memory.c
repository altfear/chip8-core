#include "chip8/memory.h"
#include "chip8/chip8.h"
#include "chip8/error.h"
#include "chip8/types.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const unsigned char font[80] = {
  0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
  0x20, 0x60, 0x20, 0x20, 0x70, // 1
  0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
  0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
  0x90, 0x90, 0xF0, 0x10, 0x10, // 4
  0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
  0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
  0xF0, 0x10, 0x20, 0x40, 0x40, // 7
  0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
  0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
  0xF0, 0x90, 0xF0, 0x90, 0x90, // A
  0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
  0xF0, 0x80, 0x80, 0x80, 0xF0, // C
  0xE0, 0x90, 0x90, 0x90, 0xE0, // D
  0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
  0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

Chip8Error chip8_load_rom(Chip8 *chip8, const uint8_t *rom_ptr, size_t rom_size) {
  if (chip8 == NULL) {
    return ERR_CHIP8_DOES_NOT_EXIST;
  }

  if (rom_ptr == NULL || rom_size == 0) {
    c8i_panic(chip8, ERR_ROM_NOT_VALID);
    return ERR_ROM_NOT_VALID;
  }

  if (rom_size > MEMORY_SIZE - ROM_START_ADDR) {
    c8i_panic(chip8, ERR_ROM_TOO_BIG);
    return ERR_ROM_TOO_BIG;
  }

  memcpy(&chip8->memory.ram[ROM_START_ADDR], rom_ptr, rom_size);

  return ERR_NONE;
}

uint32_t chip8_crc32(const uint8_t *data, size_t data_size) {

  if (data == NULL || data_size == 0) {
    return 0;
  }

  uint32_t crc32_nibble_table[16] = {
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC,
    0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
    0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C,
    0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C
  };

  uint32_t crc = 0xFFFFFFFF;
  uint8_t index = 0;

  for (size_t i = 0; i < data_size; i++) {
    index = (crc ^ data[i]) & 0x0F;
    crc = (crc >> 4) ^ crc32_nibble_table[index];
    index = (crc ^ (data[i] >> 4)) & 0x0F;
    crc = (crc >> 4) ^ crc32_nibble_table[index];
  }

  return ~crc;
}

bool c8i_init_memory(Chip8Memory *memory) {

  for (int i = 0; i < 80; i++) {
    memory->ram[FONT_START_ADDR + i] = font[i];
  }

  assert(memory->ram[FONT_START_ADDR] == 0xF0);
  assert(memory->ram[FONT_START_ADDR + 79] == 0x80);

  return true;
}
