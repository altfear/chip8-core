#include "chip8/memory.h"
#include "chip8/font.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <zlib.h>

bool chip8_load_rom(Chip8 *chip8, const char *rom_path) {
  FILE *rom = fopen(rom_path, "rb");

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

  size_t bytes_read = fread(&chip8->memory.ram[ROM_START_ADDR], sizeof(uint8_t), rom_size, rom);

  if (bytes_read != (size_t)rom_size) {
    fprintf(stderr, "Error: failed to load rom\n");
    fclose(rom);
    return false;
  } else {
    chip8->memory.rom_size = (size_t)rom_size;
  }

  fclose(rom);
  return true;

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
