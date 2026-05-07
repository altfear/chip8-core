#include "chip8/memory.h"
#include "chip8/font.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <zlib.h>

bool load_rom(Chip8 *chip8, const char *filename) {
  FILE *rom = fopen(filename, "rb");

  if (rom == NULL) {
    fprintf(stderr, "Error: failed to open the rom\n");
    return false;
  }

  fseek(rom, 0, SEEK_END);
  long rom_size = ftell(rom);
  rewind(rom);

  if (rom_size > (MEMORY_SIZE - ROM_START_ADDR)) {
    fprintf(stderr, "Error: failed to load rom, not enough space\n");
    fclose(rom);
    return false;
  }

  size_t bytes_read = fread(&chip8->memory[ROM_START_ADDR], sizeof(uint8_t), rom_size, rom);

  if (bytes_read != (size_t)rom_size) {
    fprintf(stderr, "Error: failed to load rom\n");
    fclose(rom);
    return false;
  } else {
    chip8->rom_size = (size_t)rom_size;
  }

  fclose(rom);
  return true;

}

bool verify_memory_crc32(Chip8 *chip8, uint32_t hash) {
  uint32_t calculated_hash = (uint32_t)crc32(0L, (const Bytef *)chip8->memory + ROM_START_ADDR, (uInt)chip8->rom_size);
  return calculated_hash == hash;
}


bool init_memory(Chip8 *chip8) {
  chip8->pc = 0x200;

  for (int i = 0; i < 80; i++) {
    chip8->memory[FONT_START_ADDR + i] = font[i];
  }

  assert(chip8->memory[FONT_START_ADDR] == 0xF0);
  assert(chip8->memory[FONT_START_ADDR + 79] == 0x80);

  return true;
}
