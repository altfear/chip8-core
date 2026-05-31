#ifndef ERROR_H
#define ERROR_H

#include "chip8.h"
#include "chip8/types.h"

Chip8Error assert_decode_success(Chip8 *chip8, decode_result d_result);

#endif
