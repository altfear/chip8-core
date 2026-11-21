#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "chip8/chip8.h"
#include "chip8/chip8_internal.h"


Chip8* chip8_init(Chip8 *chip8) {
  if (chip8 == NULL) {
    return NULL;
  }

  memset(chip8, 0, sizeof(Chip8));
  c8i_init_memory(&chip8->memory);
  c8i_init_cpu(&chip8->cpu);
  chip8->state = CHIP8_STATE_RUNNING;
  chip8->error_code = CHIP8_ERR_NONE;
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
  if (chip8->state == CHIP8_STATE_RUNNING) {
    op = c8i_fetch(chip8);
  }

  if (chip8->state == CHIP8_STATE_RUNNING) {
    decode_result res = c8i_decode(chip8, op);

    switch (res) {
      case OP_SUCCESS:
        break;
      case OP_SUCCESS_VBLANK:
        chip8->state = CHIP8_STATE_WAITING_NEXT_FRAME;
        break;
      case OP_WAIT_KEY:
        chip8->state = CHIP8_STATE_WAITING_INPUT;
        break;
      default:
        c8i_handle_decode_error(chip8, res);
        break;
    }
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

  for (int y = 0; y < FRAMEBUFFER_HEIGHT; y++) {
    for (int x = 0; x < FRAMEBUFFER_WIDTH; x++) {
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
  free(chip8);
}

void chip8_timers_tick(Chip8 *chip8) {
  if (chip8 == NULL) {
    return;
  }
  chip8_decrease_timers(chip8);

  if (chip8->state == CHIP8_STATE_WAITING_NEXT_FRAME) {
    chip8->state = CHIP8_STATE_RUNNING;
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

  if (chip8->state == CHIP8_STATE_WAITING_INPUT) {
    chip8->state = CHIP8_STATE_RUNNING;
  }
}

Chip8State chip8_get_status(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return CHIP8_STATE_NOT_FOUND;
  } else {
    return chip8->state;
  }
}

bool chip8_should_tick(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return false;
  }

  switch (chip8->state) {
    case CHIP8_STATE_RUNNING:
    case CHIP8_STATE_WAITING_INPUT:
      return true;

    case CHIP8_STATE_PAUSED:
    case CHIP8_STATE_STOPPED:
    case CHIP8_STATE_WAITING_NEXT_FRAME:
    default:
      return false;
  }
}

bool chip8_should_terminate(const Chip8 *chip8) {
  if (chip8 == NULL) {
    return true;
  }

  switch (chip8->state) {
    case CHIP8_STATE_RUNNING:
    case CHIP8_STATE_PAUSED:
    case CHIP8_STATE_WAITING_INPUT:
    case CHIP8_STATE_WAITING_NEXT_FRAME:
    case CHIP8_STATE_STOPPED:
      return false;

    case CHIP8_STATE_FATAL:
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
