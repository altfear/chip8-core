#ifndef ERROR_H
#define ERROR_H

#include "chip8.h"
#include "chip8/types.h"

Chip8Error c8i_assert_decode_success(Chip8 *chip8, decode_result d_result);

void c8i_panic(Chip8 *chip8, Chip8Error error_code);

#endif
