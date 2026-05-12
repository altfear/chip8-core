#ifndef CPU_H
#define CPU_H

#include "chip8/types.h"

#define OPCODE_T(op) ((op & 0xF000) >> 12)
#define OPCODE_X(op) ((op & 0x0F00) >> 8)
#define OPCODE_Y(op) ((op & 0x00F0) >> 4)
#define OPCODE_N(op) (op & 0x000F)
#define OPCODE_NN(op) (op & 0x00FF)
#define OPCODE_NNN(op) (op & 0x0FFF)


uint16_t fetch(Chip8CPU *cpu, Chip8Memory *memory);
decode_result decode(Chip8* chip8, uint16_t opcode);

void init_cpu(Chip8CPU *cpu);

decode_result decode_DXYN(Chip8* chip8, uint16_t op);

#endif
