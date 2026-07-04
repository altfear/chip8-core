#include "chip8/error.h"
#include "chip8/chip8.h"
#include "chip8/types.h"


void c8i_panic(Chip8 *chip8, Chip8Error error_code) {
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

Chip8Error c8i_assert_decode_success(Chip8 *chip8, decode_result d_result) {

  if (chip8 == NULL) {
    return ERR_CHIP8_DOES_NOT_EXIST;
  }

  if (chip8->state == FATAL_ERROR) {
    return chip8->error_code;
  }

  switch (d_result) {
    case OP_SUCCESS:
      return ERR_NONE;

    case OP_SUCCESS_DXYN:
      chip8->state = WAITING_FOR_NEXT_FRAME;
      return ERR_NONE;

    case OP_WAIT_FOR_KEY:
      chip8->state = WAITING_FOR_INPUT;
      return ERR_NONE;

    case OP_UNKNOWN:
      c8i_panic(chip8, ERR_UNKNOWN_OPCODE);
      return ERR_UNKNOWN_OPCODE;

    case OP_STACK_UNDERFLOW:
      c8i_panic(chip8, ERR_STACK_UNDERFLOW);
      return ERR_STACK_UNDERFLOW;

    case OP_STACK_OVERFLOW:
      c8i_panic(chip8, ERR_STACK_OVERFLOW);
      return ERR_STACK_OVERFLOW;

    case OP_DXYN_CLIPPED:
      c8i_panic(chip8, ERR_DXYN_MEMORY_CORRUPTION);
      return ERR_DXYN_MEMORY_CORRUPTION;

    case OP_DXYN_OUT_OF_BOUNDS:
      c8i_panic(chip8, ERR_DXYN_MEMORY_CORRUPTION);
      return ERR_DXYN_MEMORY_CORRUPTION;

    case OP_I_OUT_OF_BOUNDS:
      c8i_panic(chip8, ERR_I_OUT_OF_BOUNDS);
      return ERR_I_OUT_OF_BOUNDS;

    default:
      c8i_panic(chip8, ERR_UNKNOWN);
      return ERR_UNKNOWN;
  }
}

const char* chip8_get_error_message(Chip8Error error_code) {
  switch (error_code) {
    case ERR_CHIP8_DOES_NOT_EXIST:
      return "Chip8 instance does not exist";
    case ERR_NONE:
      return "No error";
    case ERR_PC_OUT_OF_BOUNDS:
      return "Program counter out of memory bounds";
    case ERR_I_OUT_OF_BOUNDS:
      return "Index register out of memory bounds";
    case ERR_DXYN_MEMORY_CORRUPTION:
      return "Sprite rendering (DXYN) attempted to read past memory boundaries";
    case ERR_STACK_OVERFLOW:
      return "Stack overflow";
    case ERR_STACK_UNDERFLOW:
      return "Stack underflow";
    case ERR_UNKNOWN_OPCODE:
      return "Decoder choked on an invalid or unimplemented opcode";
    case ERR_ROM_TOO_BIG:
      return "Rom size too big";
    case ERR_ROM_NOT_VALID:
      return "Failed to load rom";
    case ERR_UNKNOWN:
    case ERR_LAST:
    default:
      return "Unknown error";
  }
}

Chip8Error chip8_get_error_code(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return ERR_CHIP8_DOES_NOT_EXIST;
  } else {
    return chip8->error_code;
  }
}

const char* chip8_get_current_error_message(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  } else {
    return chip8_get_error_message(chip8_get_error_code(chip8));
  }
}
