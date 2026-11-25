#ifndef CHIP8_TYPES_H
#define CHIP8_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "chip8/chip8.h"

#define STACK_SIZE 16
#define NUM_VAR_REG 16
#define OPCODE_SIZE 2
#define DEFAULT_SEED 0xDEADBEEFu

#define KEYBOARD_SIZE CHIP8_KEYS
#define NOT_A_KEY CHIP8_KEYS

#define MEMORY_SIZE 4096
#define ROM_START_ADDR 0x200
#define MASK_4BIT 0x000F
#define MASK_8BIT 0x00FF
#define MASK_12BIT 0x0FFF

#define FONT_START_ADDR 0x50
#define FONT_GLYPH_WIDTH 4
#define FONT_GLYPH_HEIGHT 5

#define VRAM_SIZE CHIP8_HEIGHT

typedef struct {
  uint32_t seed;
  uint16_t pc;
  uint16_t i;
  uint16_t stack[STACK_SIZE];
  uint8_t sp;
  uint8_t delay_timer;
  uint8_t sound_timer;
  uint8_t v[NUM_VAR_REG];
} Chip8CPU;

typedef struct {
  uint8_t ram[MEMORY_SIZE];
  size_t rom_size;
} Chip8Memory;

typedef struct {
  uint64_t vram[VRAM_SIZE];
  uint8_t framebuffer[CHIP8_HEIGHT][CHIP8_WIDTH];
  bool framebuffer_is_dirty;
} Chip8Display;

typedef struct {
  uint16_t keys;
  uint8_t last_key;
  uint8_t target_reg;
} Chip8Keyboard;

typedef struct {
  uint8_t vf_reset : 1;
  uint8_t memory : 1;
  uint8_t display_wait : 1;
  uint8_t shifting: 1;
  uint8_t jumping: 1;
} Chip8Quirks;

struct Chip8 {
  Chip8State state;
  Chip8Error error_code;
  Chip8CPU cpu;
  Chip8Display display;
  Chip8Memory memory;
  Chip8Keyboard keyboard;
  Chip8Quirks quirks;
};

typedef enum {
  OP_PROCESSING,
  OP_SUCCESS,
  OP_SUCCESS_VBLANK,
  OP_WAIT_KEY,

  OP_ERR_DXYN_OUT_RAM,
  OP_ERR_I_OUT_RAM,
  OP_ERR_STACK_UNDERFLOW,
  OP_ERR_STACK_OVERFLOW,
  OP_ERR_UNKNOWN,

  OP_FAIL,
  OP_LAST,
} decode_result;


#endif
