#include "chip8/cpu.h"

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
   } 
}

void init_cpu(Chip8CPU *cpu) {
  cpu->pc = 0x200;
}
