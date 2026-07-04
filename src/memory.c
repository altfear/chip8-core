#include "chip8/memory.h"
#include "chip8/chip8.h"
#include "chip8/error.h"
#include "chip8/font.h"
#include "chip8/types.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>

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

bool chip8_verify_rom_crc32(const Chip8 *chip8, uint32_t crc32_hash) {
  uint32_t calculated_hash = (uint32_t)crc32(0L, (const Bytef *)chip8->memory.ram + ROM_START_ADDR, (uInt)chip8->memory.rom_size);
  return calculated_hash == crc32_hash;
}

uint32_t chip8_get_rom_crc32(const Chip8 *chip8) {
  uint32_t calculated_hash = (uint32_t)crc32(0L, (const Bytef *)chip8->memory.ram + ROM_START_ADDR, (uInt)chip8->memory.rom_size);
  return calculated_hash;
}

bool c8i_init_memory(Chip8Memory *memory) {

  for (int i = 0; i < 80; i++) {
    memory->ram[FONT_START_ADDR + i] = font[i];
  }

  assert(memory->ram[FONT_START_ADDR] == 0xF0);
  assert(memory->ram[FONT_START_ADDR + 79] == 0x80);

  return true;
}
