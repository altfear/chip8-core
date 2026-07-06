#include "chip8/error.h"
#include "chip8/chip8.h"
#include "chip8/types.h"


void c8i_panic(Chip8 *chip8, Chip8Error error_code) {
  if (chip8 == NULL) {
    return;
  }

  if (chip8->state == CHIP8_STATE_FATAL) {
    return;
  }

  switch (error_code) {
    case CHIP8_ERR_NONE:
      return;
    default:
      if ((error_code < CHIP8_ERR_LAST) && (error_code >= CHIP8_ERR_NOT_FOUND)) {
        chip8->state = CHIP8_STATE_FATAL;
        chip8->error_code = error_code;
      } else {
        chip8->state = CHIP8_STATE_FATAL;
        chip8->error_code = CHIP8_ERR_UNKNOWN;
      }
      return;
  }
}

Chip8Error c8i_assert_decode_success(Chip8 *chip8, decode_result d_result) {

  if (chip8 == NULL) {
    return CHIP8_ERR_NOT_FOUND;
  }

  if (chip8->state == CHIP8_STATE_FATAL) {
    return chip8->error_code;
  }

  switch (d_result) {
    case OP_SUCCESS:
      return CHIP8_ERR_NONE;

    case OP_SUCCESS_VBLANK:
      chip8->state = CHIP8_STATE_WAITING_NEXT_FRAME;
      return CHIP8_ERR_NONE;

    case OP_WAIT_KEY:
      chip8->state = CHIP8_STATE_WAITING_INPUT;
      return CHIP8_ERR_NONE;

    case OP_ERR_UNKNOWN:
      c8i_panic(chip8, CHIP8_ERR_UNKNOWN_OPCODE);
      return CHIP8_ERR_UNKNOWN_OPCODE;

    case OP_ERR_STACK_UNDERFLOW:
      c8i_panic(chip8, CHIP8_ERR_STACK_UNDERFLOW);
      return CHIP8_ERR_STACK_UNDERFLOW;

    case OP_ERR_STACK_OVERFLOW:
      c8i_panic(chip8, CHIP8_ERR_STACK_OVERFLOW);
      return CHIP8_ERR_STACK_OVERFLOW;

    case OP_ERR_DXYN_OUT_RAM:
      c8i_panic(chip8, CHIP8_ERR_DXYN_CORRUPTION);
      return CHIP8_ERR_DXYN_CORRUPTION;

    case OP_ERR_I_OUT_RAM:
      c8i_panic(chip8, CHIP8_ERR_I_OUT_RAM);
      return CHIP8_ERR_I_OUT_RAM;

    default:
      c8i_panic(chip8, CHIP8_ERR_UNKNOWN);
      return CHIP8_ERR_UNKNOWN;
  }
}

const char* chip8_get_error_message(Chip8Error error_code) {
  switch (error_code) {
    case CHIP8_ERR_NOT_FOUND:
      return "Chip8 instance does not exist";
    case CHIP8_ERR_NONE:
      return "No error";
    case CHIP8_ERR_PC_OUT_RAM:
      return "Program counter out of memory bounds";
    case CHIP8_ERR_I_OUT_RAM:
      return "Index register out of memory bounds";
    case CHIP8_ERR_DXYN_CORRUPTION:
      return "Sprite rendering (DXYN) attempted to read past memory boundaries";
    case CHIP8_ERR_STACK_OVERFLOW:
      return "Stack overflow";
    case CHIP8_ERR_STACK_UNDERFLOW:
      return "Stack underflow";
    case CHIP8_ERR_UNKNOWN_OPCODE:
      return "Decoder choked on an invalid or unimplemented opcode";
    case CHIP8_ERR_ROM_TOO_BIG:
      return "Rom size too big";
    case CHIP8_ERR_ROM_INVALID:
      return "Failed to load rom";
    case CHIP8_ERR_UNKNOWN:
    case CHIP8_ERR_LAST:
    default:
      return "Unknown error";
  }
}

Chip8Error chip8_get_error_code(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return CHIP8_ERR_NOT_FOUND;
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
