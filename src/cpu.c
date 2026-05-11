#include "chip8/cpu.h"
#include <stdint.h>

void decode(Chip8* chip8, uint16_t op) {
  switch (OPCODE_T(op)) {
    case 0x1:
      chip8->cpu.pc = OPCODE_NNN(op);
      break;
    case 0x6:
      chip8->cpu.v[OPCODE_X(op)] = OPCODE_NN(op);
      break;
    case 0x7:
      chip8->cpu.v[OPCODE_X(op)] += OPCODE_NN(op);
      break;
    case 0xA:
      chip8->cpu.i = OPCODE_NNN(op);
      break;
    case 0xD:
      decode_DXYN(chip8, op);
      break;
  } 
}

void init_cpu(Chip8CPU *cpu) {
  cpu->pc = 0x200;
}

void decode_DXYN(Chip8* chip8, uint16_t op) {
  chip8->cpu.v[0xf] = 0x0;
  size_t start = chip8->cpu.i;
  uint8_t x = chip8->cpu.v[OPCODE_X(op)] % 64;
  uint8_t y = chip8->cpu.v[OPCODE_Y(op)] % 32;
  uint8_t n = OPCODE_N(op);
  uint64_t sprite_line_mask = 0x0;
  uint8_t sprite_line = 0x0;

  for (int i = 0; i < n; i++) {
    sprite_line = chip8->memory.ram[start + i];
    sprite_line_mask = (uint64_t)sprite_line << 56;
    sprite_line_mask >>= x;

    if (y + i < VRAM_SIZE) {
      if ((chip8->display.vram[y + i] & sprite_line_mask) != 0) {
        chip8->cpu.v[0xf] = 0x1;
      }
      chip8->display.vram[y + i] ^= sprite_line_mask;
    }
  }
}
