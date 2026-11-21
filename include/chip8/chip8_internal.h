#ifndef CHIP8_INTERNAL_H
#define CHIP8_INTERNAL_H

#include <stdint.h>
#include "chip8/types.h"
#include "chip8.h"


uint16_t c8i_fetch(Chip8* chip8);
decode_result c8i_decode(Chip8* chip8, uint16_t opcode);
void c8i_init_cpu(Chip8CPU *cpu);
void c8i_decrease_timers(Chip8* chip8);

Chip8Error c8i_handle_decode_error(Chip8 *chip8, decode_result d_result);
void c8i_panic(Chip8 *chip8, Chip8Error error_code);

bool c8i_init_memory(Chip8Memory *chip8);

#endif
