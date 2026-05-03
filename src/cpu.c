#include "chip8/cpu.h"

void decode(Chip8* chip8, uint16_t opcode) {
  switch (OPCODE_T(opcode)) {
    case 0x1:
      chip8->pc = OPCODE_NNN(opcode);
      break;
   } 
}
