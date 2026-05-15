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
