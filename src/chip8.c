#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "chip8/chip8.h"
#include "chip8/memory.h"
#include "chip8/cpu.h"
#include "chip8/types.h"
#include "chip8/error.h"



Chip8* chip8_init(Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  }

  memset(chip8, 0, sizeof(Chip8));
  c8i_init_memory(&chip8->memory);
  c8i_init_cpu(&chip8->cpu);
  chip8->state = RUNNING;
  chip8->error_code = ERR_NONE;
  chip8->keyboard.last_key = NOT_A_KEY;
  chip8_set_quirks(chip8, CHIP8_PRESET_CLASSIC);

  return chip8;
}

Chip8* chip8_create(void) {
  Chip8 *chip8 = calloc(1, sizeof(Chip8));

  if (chip8 == NULL) {
    return NULL;
  }

  chip8_init(chip8);

  return chip8;
}

bool chip8_set_seed(Chip8 *chip8, uint32_t seed) {
  if (chip8 == NULL) return false;
  if (seed == 0) return false;
  chip8->cpu.seed = seed;
  return true;
}

void chip8_tick(Chip8 *chip8) {
  if (chip8 == NULL) return;

  uint16_t op = 0;
  if (chip8->state == RUNNING) {
    op = c8i_fetch(chip8);
  }

  if (chip8->state == RUNNING) {
    c8i_assert_decode_success(chip8, c8i_decode(chip8, op));
  }
}


const framebuffer_t* chip8_update_framebuffer(Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  }

  if (!chip8->display.framebuffer_is_dirty) {
    return &chip8->display.framebuffer;
  }

  uint64_t mask;

  for (int y = 0; y <= 31; y++) {
    for (int x = 0; x <= 63; x++) {
      mask = (1ULL << 63) >> x;
      if (chip8->display.vram[y] & mask) {
        chip8->display.framebuffer[y][x] = 255;
      } else {
        chip8->display.framebuffer[y][x] = 0;
      }
    }
  }

  chip8->display.framebuffer_is_dirty = false;
  return &chip8->display.framebuffer;
}

bool chip8_is_framebuffer_dirty(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return false;
  }

  return chip8->display.framebuffer_is_dirty;
}

void chip8_destroy(Chip8 *chip8) {
  if (chip8 == NULL) return;
  free(NULL);
}

void chip8_timers_tick(Chip8 *chip8) {
  if (chip8 == NULL) {
    return;
  }
  chip8_decrease_timers(chip8);

  if (chip8->state == WAITING_FOR_NEXT_FRAME) {
    chip8->state = RUNNING;
  }
}

bool chip8_is_beep(const Chip8 *chip8) {
  if (chip8 == NULL) return false;
  return chip8->cpu.sound_timer > 0;
}

void chip8_send_keyboard(Chip8 *chip8, uint8_t keyboard[16]) {
  if (chip8 == NULL) {
    return;
  }

  chip8->keyboard.keys = 0;
  for (int i = 0; i < KEYBOARD_SIZE; i++) {
    if (keyboard[i]) {
      chip8->keyboard.keys |= 1 << i;
    }
  }

  if (chip8->state == WAITING_FOR_INPUT) {
    chip8->state = RUNNING;
  }
}

Chip8State chip8_get_status(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return DOES_NOT_EXIST;
  } else {
    return chip8->state;
  }
}

Chip8Error chip8_get_error_code(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return ERR_CHIP8_DOES_NOT_EXIST;
  } else {
    return chip8->error_code;
  }
}

const char* chip8_get_error_message(Chip8Error error_code) {
  switch (error_code) {
    case ERR_NONE:
      return NULL;
    case ERR_PC_OUT_OF_BOUNDS:
      return "Program counter out of memory bounds";
    case ERR_DXYN_MEMORY_CORRUPTION:
      return "Sprite rendering (DXYN) attempted to read past memory boundaries";
    case ERR_STACK_OVERFLOW:
      return "Stack overflow";
    case ERR_STACK_UNDERFLOW:
      return "Stack underflow";
    case ERR_UNKNOWN_OPCODE:
      return "Decoder choked on an invalid or unimplemented opcode";
    default:
      return NULL;
  }
}

const char* chip8_get_current_error_message(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  } else {
    return chip8_get_error_message(chip8_get_error_code(chip8));
  }
}

bool chip8_should_tick(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return false;
  }

  switch (chip8->state) {
    case RUNNING:
    case WAITING_FOR_INPUT:
      return true;

    case PAUSED:
    case STOPPED:
    case WAITING_FOR_NEXT_FRAME:
    default:
      return false;
  }
}

bool chip8_should_terminate(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return true;
  }

  switch (chip8->state) {
    case RUNNING:
    case PAUSED:
    case WAITING_FOR_INPUT:
    case WAITING_FOR_NEXT_FRAME:
    case STOPPED:
      return false;

    case FATAL_ERROR:
    default:
      return true;
  }
}

void chip8_set_quirks(Chip8 *chip8, uint8_t mask) {
  if (chip8 == NULL) {
    return;
  }
  chip8->quirks.vf_reset = (mask & CHIP8_QUIRK_VF_RESET) ? 1 : 0;
  chip8->quirks.memory = (mask & CHIP8_QUIRK_MEMORY) ? 1 : 0;
  chip8->quirks.display_wait = (mask & CHIP8_QUIRK_DISPLAY_WAIT) ? 1 : 0;
  chip8->quirks.clipping = (mask & CHIP8_QUIRK_CLIPPING) ? 1 : 0;
  chip8->quirks.shifting = (mask & CHIP8_QUIRK_SHIFTING) ? 1 : 0;
  chip8->quirks.jumping = (mask & CHIP8_QUIRK_JUMPING) ? 1 : 0;
}
