#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "chip8/chip8.h"
#include "chip8/memory.h"
#include "chip8/cpu.h"
#include "chip8/types.h"



Chip8* chip8_init(Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  }

  memset(chip8, 0, sizeof(Chip8));
  init_memory(&chip8->memory);
  init_cpu(&chip8->cpu);
  chip8->state = RUNNING;
  chip8->error_code = ERR_NONE;
  return chip8;
}

Chip8* chip8_create(void) {
  Chip8 *chip8 = calloc(1, sizeof(Chip8));

  if (chip8 == NULL) {
    return NULL;
  }

  chip8_init(chip8);

  return chip8;
}

void chip8_tick(Chip8 *chip8) {
  if (chip8 == NULL) return;

  uint16_t op = 0;
  if (chip8->state == RUNNING) {
    op = fetch(chip8);
  }

  if (chip8->state == RUNNING) {
    decode(chip8, op);
  }
}


const framebuffer_t* chip8_update_framebuffer(Chip8 *chip8) {

  if (!chip8->display.framebuffer_is_dirty) {
    return &chip8->display.framebuffer;
  }

  uint64_t mask;

  for (int y = 0; y <= 31; y++) {
    for (int x = 0; x <= 63; x++) {
      mask = (1ULL << 63) >> x;
      if (chip8->display.vram[y] & mask) {
        chip8->display.framebuffer[y][x] = 1;
      } else {
        chip8->display.framebuffer[y][x] = 0;
      }
    }
  }

  chip8->display.framebuffer_is_dirty = false;
  return &chip8->display.framebuffer;
}

bool chip8_is_framebuffer_dirty(const Chip8 *chip8) {
  return chip8->display.framebuffer_is_dirty;
}

void chip8_destroy(Chip8 *chip8) {
  if (chip8 == NULL) return;
  free(NULL);
}

bool chip8_load_rom(Chip8 *chip8, const char *rom_path) {
  return load_rom(&chip8->memory, rom_path);
}

bool chip8_verify_rom_crc32(const Chip8 *chip8, uint32_t crc32_hash) {
  return verify_memory_crc32(&chip8->memory, crc32_hash);
}

uint32_t chip8_get_rom_crc32(const Chip8 *chip8) {
  return get_rom_crc32(&chip8->memory);
}
