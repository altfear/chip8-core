#include "chip8/error.h"
#include "chip8/chip8.h"
#include "chip8/types.h"


void chip8_panic(Chip8 *chip8, Chip8Error error_code) {
  if (chip8 == NULL) {
    return;
  }

  if (chip8->state == FATAL_ERROR) {
    return;
  }

  switch (error_code) {
    case ERR_NONE:
      return;
    default:
      if ((error_code < ERR_LAST) && (error_code >= ERR_CHIP8_DOES_NOT_EXIST)) {
        chip8->state = FATAL_ERROR;
        chip8->error_code = error_code;
      } else {
        chip8->state = FATAL_ERROR;
        chip8->error_code = ERR_UNKNOWN;
      }
      return;
  }
}

Chip8Error assert_decode_success(Chip8 *chip8, decode_result d_result) {

  if (chip8 == NULL) {
    return ERR_CHIP8_DOES_NOT_EXIST;
  }

  if (chip8->state == FATAL_ERROR) {
    return chip8->error_code;
  }

  switch (d_result) {
    case OP_SUCCESS:
      return ERR_NONE;

    case OP_WAIT_FOR_KEY:
      chip8->state = WAITING_FOR_INPUT;
      return ERR_NONE;

    case OP_UNKNOWN:
      chip8_panic(chip8, ERR_UNKNOWN_OPCODE);
      return ERR_UNKNOWN_OPCODE;

    case OP_STACK_UNDERFLOW:
      chip8_panic(chip8, ERR_STACK_UNDERFLOW);
      return ERR_STACK_UNDERFLOW;

    case OP_STACK_OVERFLOW:
      chip8_panic(chip8, ERR_STACK_OVERFLOW);
      return ERR_STACK_OVERFLOW;

    case OP_DXYN_CLIPPED:
      chip8_panic(chip8, ERR_DXYN_MEMORY_CORRUPTION);
      return ERR_DXYN_MEMORY_CORRUPTION;

    case OP_DXYN_OUT_OF_BOUNDS:
      chip8_panic(chip8, ERR_DXYN_MEMORY_CORRUPTION);
      return ERR_DXYN_MEMORY_CORRUPTION;

    case OP_I_OUT_OF_BOUNDS:
      chip8_panic(chip8, ERR_I_OUT_OF_BOUNDS);
      return ERR_I_OUT_OF_BOUNDS;

    default:
      chip8_panic(chip8, ERR_UNKNOWN);
      return ERR_UNKNOWN;
  }
}
