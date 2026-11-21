#include <stdint.h>
#include <string.h>

#include "chip8/chip8.h"
#include "chip8/chip8_internal.h"
#include "chip8/types.h"


#define OPCODE_T(op)   (((op) & 0xF000) >> 12)
#define OPCODE_X(op)   (((op) & 0x0F00) >> 8 )
#define OPCODE_Y(op)   (((op) & 0x00F0) >> 4 )
#define OPCODE_N(op)   ((op)  & 0x000F)
#define OPCODE_NN(op)  ((op)  & 0x00FF)
#define OPCODE_NNN(op) ((op)  & 0x0FFF)

static decode_result decode_DXYN(Chip8* chip8, uint16_t op);
static decode_result decode_8XYN(Chip8* chip8, uint16_t op);
static decode_result decode_FXNN(Chip8* chip8, uint16_t op);
static decode_result decode_EXNN(Chip8* chip8, uint16_t op);
static uint32_t xorshift32(uint32_t seed);

uint16_t c8i_fetch(Chip8* chip8) {
  if (chip8->cpu.pc + 1 >= MEMORY_SIZE) {
    c8i_panic(chip8, CHIP8_ERR_PC_OUT_RAM);
    return 0;
  }

  uint16_t hbyte = (uint16_t)chip8->memory.ram[chip8->cpu.pc];
  uint16_t lbyte = (uint16_t)chip8->memory.ram[chip8->cpu.pc + 1];
  chip8->cpu.pc += OPCODE_SIZE;

  return (hbyte << 8) | lbyte;
}

decode_result c8i_decode(Chip8* chip8, uint16_t op) {
  decode_result d_result = OP_PROCESSING;
  switch (OPCODE_T(op)) {
    case 0x0:
      if (op == 0x00E0) {
        memset(chip8->display.vram, 0, VRAM_SIZE * sizeof(uint64_t));
        chip8->display.framebuffer_is_dirty = true;
        d_result = OP_SUCCESS;
        break;
      }
      if (op == 0x00EE) {
        if (chip8->cpu.sp > 0) {
          chip8->cpu.sp--;
          chip8->cpu.pc = chip8->cpu.stack[chip8->cpu.sp];
          d_result = OP_SUCCESS;
          break;
        } else {
          d_result = OP_ERR_STACK_UNDERFLOW;
          break;
        }
      }
      d_result = OP_SUCCESS;
      break;

    case 0x1:
      chip8->cpu.pc = OPCODE_NNN(op);
      d_result = OP_SUCCESS;
      break;

    case 0x2:
      if (chip8->cpu.sp < STACK_SIZE) {
        chip8->cpu.stack[chip8->cpu.sp++] = chip8->cpu.pc;
        chip8->cpu.pc = OPCODE_NNN(op);
      } else {
        d_result = OP_ERR_STACK_OVERFLOW;
        break;
      }
      d_result = OP_SUCCESS;
      break;

    case 0x3:
      if (chip8->cpu.v[OPCODE_X(op)] == OPCODE_NN(op)) chip8->cpu.pc += 2;
      d_result = OP_SUCCESS;
      break;

    case 0x4:
      if (chip8->cpu.v[OPCODE_X(op)] != OPCODE_NN(op)) chip8->cpu.pc += 2;
      d_result = OP_SUCCESS;
      break;

    case 0x5:
      if (OPCODE_N(op) != 0) {
        d_result = OP_ERR_UNKNOWN;
        break;
      }
      if (chip8->cpu.v[OPCODE_X(op)] == chip8->cpu.v[OPCODE_Y(op)]) {
        chip8->cpu.pc += 2;
      }
      d_result = OP_SUCCESS;
      break;

    case 0x6:
      chip8->cpu.v[OPCODE_X(op)] = OPCODE_NN(op);
      d_result = OP_SUCCESS;
      break;

    case 0x7:
      chip8->cpu.v[OPCODE_X(op)] += OPCODE_NN(op);
      d_result = OP_SUCCESS;
      break;

    case 0x8:
      d_result = decode_8XYN(chip8, op);
      break;

    case 0x9:
      if (OPCODE_N(op) != 0) {
        d_result = OP_ERR_UNKNOWN;
        break;
      }
      if (chip8->cpu.v[OPCODE_X(op)] != chip8->cpu.v[OPCODE_Y(op)]) {
        chip8->cpu.pc += 2;
      }
      d_result = OP_SUCCESS;
      break;

    case 0xA:
      chip8->cpu.i = OPCODE_NNN(op);
      d_result = OP_SUCCESS;
      break;

    case 0xB:
      if (chip8->quirks.jumping) {
        chip8->cpu.pc = (chip8->cpu.v[OPCODE_X(op)] + OPCODE_NNN(op)) & MASK_12BIT;
      } else {
        chip8->cpu.pc = (chip8->cpu.v[0] + OPCODE_NNN(op)) & MASK_12BIT;
      }
      d_result = OP_SUCCESS;
      break;

    case 0xC:
      chip8->cpu.seed = xorshift32(chip8->cpu.seed);
      chip8->cpu.v[OPCODE_X(op)] = (uint8_t)chip8->cpu.seed & OPCODE_NN(op);
      d_result = OP_SUCCESS;
      break;

    case 0xD:
      d_result = decode_DXYN(chip8, op);
      break;

    case 0xE:
      d_result = decode_EXNN(chip8, op);
      break;

    case 0xF:
      d_result = decode_FXNN(chip8, op);
      break;
  }

  if (d_result == OP_PROCESSING) {
    return OP_ERR_UNKNOWN;
  } else {
    return d_result;
  }
}

void c8i_init_cpu(Chip8CPU *cpu) {
  cpu->pc = ROM_START_ADDR;
  cpu->seed = DEFAULT_SEED;
}

static decode_result decode_DXYN(Chip8* chip8, uint16_t op) {

  size_t start = chip8->cpu.i;
  uint8_t n = OPCODE_N(op);

  if (start >= MEMORY_SIZE || start + n > MEMORY_SIZE) {
    return OP_ERR_DXYN_OUT_RAM;
  }

  uint8_t x = chip8->cpu.v[OPCODE_X(op)] % 64;
  uint8_t y = chip8->cpu.v[OPCODE_Y(op)] % 32;
  uint64_t sprite_line_mask = 0x0;
  uint8_t sprite_line = 0x0;
  chip8->cpu.v[0xf] = 0x0;

  for (int i = 0; i < n; i++) {
    sprite_line = chip8->memory.ram[start + i];
    sprite_line_mask = (uint64_t)sprite_line << 56;
    sprite_line_mask >>= x;

    if (y + i < VRAM_SIZE) {
      if ((chip8->display.vram[y + i] & sprite_line_mask) != 0) {
        chip8->cpu.v[0xf] = 0x1;
      }
      chip8->display.vram[y + i] ^= sprite_line_mask;
    }
  }
  chip8->display.framebuffer_is_dirty = true;

  if (chip8->quirks.display_wait) {
    return OP_SUCCESS_VBLANK;
  }

  return OP_SUCCESS;
}

static decode_result decode_8XYN(Chip8* chip8, uint16_t op) {
  switch (OPCODE_N(op)) {
    case 0:
      chip8->cpu.v[OPCODE_X(op)] = chip8->cpu.v[OPCODE_Y(op)];
      return OP_SUCCESS;

    case 1:
      chip8->cpu.v[OPCODE_X(op)] |= chip8->cpu.v[OPCODE_Y(op)];
      if (chip8->quirks.vf_reset) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;

    case 2:
      chip8->cpu.v[OPCODE_X(op)] &= chip8->cpu.v[OPCODE_Y(op)];
      if (chip8->quirks.vf_reset) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;

    case 3:
      chip8->cpu.v[OPCODE_X(op)] ^= chip8->cpu.v[OPCODE_Y(op)];
      if (chip8->quirks.vf_reset) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;

    case 4: {
      uint8_t x = chip8->cpu.v[OPCODE_X(op)];
      uint8_t y = chip8->cpu.v[OPCODE_Y(op)];
      uint8_t x_plus_y = x + y;

      chip8->cpu.v[OPCODE_X(op)] += chip8->cpu.v[OPCODE_Y(op)];
      if (x_plus_y < x) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 1;
      } else {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;
    }

    case 5: {
      uint8_t x = chip8->cpu.v[OPCODE_X(op)];
      uint8_t y = chip8->cpu.v[OPCODE_Y(op)];

      chip8->cpu.v[OPCODE_X(op)] -= chip8->cpu.v[OPCODE_Y(op)];
      if (x >= y) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 1;
      } else {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;
    }

    case 6: {
      int right_bit = 0;

      if (chip8->quirks.shifting) {
        right_bit = chip8->cpu.v[OPCODE_X(op)] & 0x1;
        chip8->cpu.v[OPCODE_X(op)] >>= 1;
      } else {
        right_bit = chip8->cpu.v[OPCODE_Y(op)] & 0x1;
        chip8->cpu.v[OPCODE_X(op)] = chip8->cpu.v[OPCODE_Y(op)] >> 1;
      }

      chip8->cpu.v[NUM_VAR_REG - 1] = right_bit;
      return OP_SUCCESS;
    }

    case 7: {
      uint8_t x = chip8->cpu.v[OPCODE_X(op)];
      uint8_t y = chip8->cpu.v[OPCODE_Y(op)];

      chip8->cpu.v[OPCODE_X(op)] = y - x;
      if (y >= x) {
        chip8->cpu.v[NUM_VAR_REG - 1] = 1;
      } else {
        chip8->cpu.v[NUM_VAR_REG - 1] = 0;
      }
      return OP_SUCCESS;
    }

    case 0xE: {
      int left_bit = 0;

      if (chip8->quirks.shifting) {
        left_bit = (chip8->cpu.v[OPCODE_X(op)] & 0x80) >> 7;
        chip8->cpu.v[OPCODE_X(op)] <<= 1;
      } else {
        left_bit = (chip8->cpu.v[OPCODE_Y(op)] & 0x80) >> 7;
        chip8->cpu.v[OPCODE_X(op)]  = chip8->cpu.v[OPCODE_Y(op)] << 1;
      }

      chip8->cpu.v[NUM_VAR_REG - 1] = left_bit;
      return OP_SUCCESS;
    }
  }

  return OP_ERR_UNKNOWN;
}

static decode_result decode_FXNN(Chip8* chip8, uint16_t op) {
  switch (OPCODE_NN(op)) {

    case 0x07:
      chip8->cpu.v[OPCODE_X(op)] = chip8->cpu.delay_timer;
      return OP_SUCCESS;

    case 0x0A:
      if (chip8->keyboard.last_key == NOT_A_KEY) {
        for (int i = 0; i < KEYBOARD_SIZE; i++) {
          if ((chip8->keyboard.keys >> i) & 1) {
            // STATE 2: Key is pressed, tracking started
            chip8->keyboard.last_key = i;
            chip8->cpu.pc -= OPCODE_SIZE;
            return OP_WAIT_KEY;
          }
        }
        // STATE 1: Keyboard is empty and no key is being tracked yet
        chip8->cpu.pc -= OPCODE_SIZE;
        return OP_WAIT_KEY;
      }

      // STATE 3: Key is locked, waiting for release
      if (!((chip8->keyboard.keys >> chip8->keyboard.last_key) & 1)) {
        // Key has released
        chip8->cpu.v[OPCODE_X(op)] = chip8->keyboard.last_key;
        chip8->keyboard.last_key = NOT_A_KEY;
        return OP_SUCCESS;
      }
      // Key has not released
      chip8->cpu.pc -= OPCODE_SIZE;
      return OP_WAIT_KEY;

    case 0x1E:
      chip8->cpu.i += chip8->cpu.v[OPCODE_X(op)];
      chip8->cpu.i &= MASK_12BIT;
      return OP_SUCCESS;

    case 0x15:
      chip8->cpu.delay_timer = chip8->cpu.v[OPCODE_X(op)];
      return OP_SUCCESS;

    case 0x18:
      chip8->cpu.sound_timer = chip8->cpu.v[OPCODE_X(op)];
      return OP_SUCCESS;

    case 0x29: {
      uint8_t glyph_number = chip8->cpu.v[OPCODE_X(op)] & MASK_4BIT;
      chip8->cpu.i = (FONT_START_ADDR + glyph_number * FONT_GLYPH_HEIGHT) & MASK_12BIT;
      return OP_SUCCESS;
    }

    case 0x33: {
      if (chip8->cpu.i < MEMORY_SIZE - 2) {
        int Vx = chip8->cpu.v[OPCODE_X(op)];
        chip8->memory.ram[chip8->cpu.i + 2] = Vx % 10;
        chip8->memory.ram[chip8->cpu.i + 1] = (Vx / 10) % 10;
        chip8->memory.ram[chip8->cpu.i] = Vx / 100;
        return OP_SUCCESS;
      } else {
        return OP_ERR_I_OUT_RAM;
      }
    }

    case 0x55: {
      int X = OPCODE_X(op);
      int i_start = chip8->cpu.i;

      if (i_start + X < MEMORY_SIZE) {
        for (int i = 0; i <= X; i++) {
          chip8->memory.ram[i_start + i] = chip8->cpu.v[i];
        }

        if (chip8->quirks.memory) {
          chip8->cpu.i = (i_start + X + 1) & MASK_12BIT;
        }
        return OP_SUCCESS;

      } else {
        return OP_ERR_I_OUT_RAM;
      }
    }

    case 0x65: {
      int X = OPCODE_X(op);
      int i_start = chip8->cpu.i;

      if (i_start + X < MEMORY_SIZE) {
        for (int i = 0; i <= X; i++) {
          chip8->cpu.v[i] = chip8->memory.ram[i_start + i];
        }

        if (chip8->quirks.memory) {
          chip8->cpu.i = (i_start + X + 1) & MASK_12BIT;
        }
        return OP_SUCCESS;

      } else {
        return OP_ERR_I_OUT_RAM;
      }
    }
  }

  return OP_ERR_UNKNOWN;
}

static decode_result decode_EXNN(Chip8* chip8, uint16_t op) {

  int key_number = chip8->cpu.v[OPCODE_X(op)] & MASK_4BIT;
  int is_key_pressed = (chip8->keyboard.keys >> key_number) & 1;

  switch (OPCODE_NN(op)) {
    case 0x9E:
      if (is_key_pressed) {
        chip8->cpu.pc += OPCODE_SIZE;
      }
      return OP_SUCCESS;

    case 0xA1:
      if (!is_key_pressed) {
        chip8->cpu.pc += OPCODE_SIZE;
      }
      return OP_SUCCESS;
  }

  return OP_ERR_UNKNOWN;
}

void chip8_decrease_timers(Chip8* chip8) {
  if (chip8 != NULL) {
    if (chip8->cpu.delay_timer > 0) {
      chip8->cpu.delay_timer--;
    }
    if (chip8->cpu.sound_timer > 0) {
      chip8->cpu.sound_timer--;
    }
  }
}

static uint32_t xorshift32(uint32_t seed) {
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return seed;
}
