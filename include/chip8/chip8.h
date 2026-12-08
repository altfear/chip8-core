#ifndef CHIP8_H
#define CHIP8_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum {
  CHIP8_WIDTH = 64,
  CHIP8_HEIGHT = 32,
  CHIP8_KEYS = 16,
  CHIP8_PIXEL_ON = 255,
  CHIP8_PIXEL_OFF = 0,
  CHIP8_ROM_MAX_SIZE = 4096 - 0x200,
  CHIP8_KEY_DOWN = 1,
  CHIP8_KEY_UP = 0,
};

typedef enum {
  CHIP8_ERR_NOT_FOUND = -1,
  CHIP8_ERR_NONE,
  CHIP8_ERR_PC_OUT_RAM,
  CHIP8_ERR_I_OUT_RAM,
  CHIP8_ERR_DXYN_CORRUPTION,
  CHIP8_ERR_STACK_UNDERFLOW,
  CHIP8_ERR_STACK_OVERFLOW,
  CHIP8_ERR_UNKNOWN_OPCODE,
  CHIP8_ERR_UNKNOWN,
  CHIP8_ERR_ROM_TOO_BIG,
  CHIP8_ERR_ROM_INVALID,
  CHIP8_ERR_LAST,
} Chip8Error;

typedef enum {
  CHIP8_STATE_NOT_FOUND = -1,
  CHIP8_STATE_RUNNING,
  CHIP8_STATE_WAITING_INPUT,
  CHIP8_STATE_WAITING_NEXT_FRAME,
  CHIP8_STATE_FATAL,
} Chip8State;

typedef enum {
  CHIP8_QUIRK_VF_RESET     = 1 << 0,
  CHIP8_QUIRK_MEMORY       = 1 << 1,
  CHIP8_QUIRK_DISPLAY_WAIT = 1 << 2,
  CHIP8_QUIRK_SHIFTING     = 1 << 3,
  CHIP8_QUIRK_JUMPING      = 1 << 4,

  CHIP8_PRESET_CLASSIC     = CHIP8_QUIRK_VF_RESET |
                             CHIP8_QUIRK_MEMORY   |
                             CHIP8_QUIRK_DISPLAY_WAIT,

  CHIP8_PRESET_MODERN      = CHIP8_QUIRK_SHIFTING |
                             CHIP8_QUIRK_JUMPING,
} Chip8QuirksFlags;

typedef uint8_t chip8_framebuffer_t[CHIP8_HEIGHT][CHIP8_WIDTH];
typedef struct Chip8 Chip8;

#define CHIP8_EXPORT __attribute__((visibility("default")))


CHIP8_EXPORT Chip8 *chip8_create(void);
CHIP8_EXPORT Chip8 *chip8_init(Chip8 *chip8);
CHIP8_EXPORT void chip8_destroy(Chip8 *chip8);

CHIP8_EXPORT Chip8Error chip8_load_rom(Chip8 *chip8, const uint8_t *rom_ptr, size_t rom_size);
CHIP8_EXPORT void chip8_set_quirks(Chip8 *chip8, uint8_t mask);
CHIP8_EXPORT bool chip8_set_seed(Chip8 *chip8, uint32_t seed);

CHIP8_EXPORT void chip8_tick(Chip8 *chip8);
CHIP8_EXPORT void chip8_timers_tick(Chip8 *chip8);
CHIP8_EXPORT bool chip8_should_tick(const Chip8 *chip8);
CHIP8_EXPORT bool chip8_should_terminate(const Chip8 *chip8);
CHIP8_EXPORT Chip8State chip8_get_status(const Chip8 *chip8);

CHIP8_EXPORT bool chip8_is_framebuffer_dirty(const Chip8 *chip8);
CHIP8_EXPORT chip8_framebuffer_t *chip8_update_framebuffer(Chip8 *chip8);
CHIP8_EXPORT bool chip8_is_beep(const Chip8 *chip8);
CHIP8_EXPORT void chip8_send_keyboard(Chip8 *chip8, uint8_t keyboard[CHIP8_KEYS]);

CHIP8_EXPORT Chip8Error chip8_get_error_code(const Chip8 *chip8);
CHIP8_EXPORT const char *chip8_get_error_message(Chip8Error error_code);
CHIP8_EXPORT const char *chip8_get_current_error_message(const Chip8 *chip8);

CHIP8_EXPORT uint32_t chip8_crc32(const uint8_t *data, size_t data_size);

#endif
