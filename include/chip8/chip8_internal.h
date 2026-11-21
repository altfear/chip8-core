#ifndef CHIP8_INTERNAL_H
#define CHIP8_INTERNAL_H

#include <stdint.h>
#include "chip8/types.h"
#include "chip8.h"

#define OPCODE_T(op) ((op & 0xF000) >> 12)
#define OPCODE_X(op) ((op & 0x0F00) >> 8)
#define OPCODE_Y(op) ((op & 0x00F0) >> 4)
#define OPCODE_N(op) (op & 0x000F)
#define OPCODE_NN(op) (op & 0x00FF)
#define OPCODE_NNN(op) (op & 0x0FFF)

uint16_t c8i_fetch(Chip8* chip8);
decode_result c8i_decode(Chip8* chip8, uint16_t opcode);
void c8i_init_cpu(Chip8CPU *cpu);

Chip8Error c8i_assert_decode_success(Chip8 *chip8, decode_result d_result);
void c8i_panic(Chip8 *chip8, Chip8Error error_code);

bool c8i_init_memory(Chip8Memory *chip8);

#endif
