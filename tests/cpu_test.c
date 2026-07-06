#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unity.h>
#include <string.h>
#include <stdlib.h>

#include "chip8/chip8.h"
#include "chip8/cpu.h"
#include "chip8/error.h"
#include "chip8/memory.h"
#include "chip8/types.h"
#include "unity_internals.h"

#include <unistd.h>
#include <sys/wait.h>

#define ASSERT_NO_CRASH(statement) do { \
  pid_t pid = fork(); \
  if (pid == 0) { \
    statement; \
    _exit(0); \
  } \
  int status; \
  waitpid(pid, &status, 0); \
  if (WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV) { \
    TEST_FAIL_MESSAGE("Critical error: " #statement " caused Segmentation Fault!"); \
  } \
} while(0)


Chip8 chip8;

void setUp(void) {
  chip8_init(&chip8);
}

void tearDown(void) {}


void op_00E0_test(void) {

  uint64_t snapshot[32];
  memcpy(snapshot, chip8.display.vram, VRAM_SIZE * sizeof(uint64_t));

  chip8.display.framebuffer_is_dirty = false;
  chip8.display.vram[0] = -1;
  chip8.display.vram[15] = -1;
  chip8.display.vram[31] = -1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x00E0));

  TEST_ASSERT_EQUAL_INT(1, chip8.display.framebuffer_is_dirty);
  TEST_ASSERT_EQUAL_MEMORY(snapshot, chip8.display.vram, VRAM_SIZE * sizeof(uint64_t));
}

void op_00EE_test(void) {
  chip8.cpu.stack[1] = 0xAAA;
  chip8.cpu.sp = 2;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x00EE));

  TEST_ASSERT_EQUAL_UINT16(1, chip8.cpu.sp);
  TEST_ASSERT_EQUAL_UINT16(0xAAA, chip8.cpu.pc);


  chip8.cpu.stack[0] = 0xBBB;
  chip8.cpu.sp = 0;
  chip8.cpu.pc = 0xAAA;

  TEST_ASSERT_EQUAL_INT(OP_ERR_STACK_UNDERFLOW, c8i_decode(&chip8, 0x00EE));

  TEST_ASSERT_EQUAL_UINT16(0xAAA, chip8.cpu.pc);
}

void op_1NNN_test(void) {
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x1ABC));
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.pc);
}

void op_2NNN_test(void) {
  chip8.cpu.sp = 2;
  chip8.cpu.pc = 0xBBB;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x2AAA));

  TEST_ASSERT_EQUAL_UINT16(0xAAA, chip8.cpu.pc);
  TEST_ASSERT_EQUAL_UINT16(0xBBB, chip8.cpu.stack[2]);
  TEST_ASSERT_EQUAL_UINT8(3, chip8.cpu.sp);


  chip8.cpu.sp = 16;
  chip8.cpu.pc = 0xBBB;
  chip8.cpu.stack[15] = 0xAAA;

  TEST_ASSERT_EQUAL_INT(OP_ERR_STACK_OVERFLOW, c8i_decode(&chip8, 0x2CCC));

  TEST_ASSERT_EQUAL_UINT16(0xBBB, chip8.cpu.pc);
  TEST_ASSERT_EQUAL_UINT16(0xAAA, chip8.cpu.stack[15]);
  TEST_ASSERT_EQUAL_UINT8(16, chip8.cpu.sp);
}

void op_6XNN_test(void) {
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x61AB));
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
}

void op_7XNN_test(void) {
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x71AB));
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x71AB));
  TEST_ASSERT_EQUAL_HEX8(0x56, chip8.cpu.v[0x1]);
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
}

void op_8XY0_test(void) {
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8120));

  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
}

void op_8XY1_test(void) {
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;
  chip8.quirks.vf_reset = 1;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8121));
  TEST_ASSERT_EQUAL_INT(0xC0 | 0xAA, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8_init(&chip8);

  chip8.cpu.v[15] = 1;
  chip8.quirks.vf_reset = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8121));
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

}

void op_8XY2_test(void) {
  chip8.quirks.vf_reset = 1;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8122));
  TEST_ASSERT_EQUAL_INT(0xC0 & 0xAA, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8_init(&chip8);

  chip8.cpu.v[15] = 1;
  chip8.quirks.vf_reset = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8121));
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);
}

void op_8XY3_test(void) {
  chip8.quirks.vf_reset = 1;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8123));
  TEST_ASSERT_EQUAL_INT(0xC0 ^ 0xAA, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8_init(&chip8);

  chip8.cpu.v[15] = 1;
  chip8.quirks.vf_reset = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8121));
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);
}

void op_8XY4_test(void) {
  chip8.cpu.v[1] = 0x0F;
  chip8.cpu.v[2] = 0xF0;
  chip8.cpu.v[15] = 1;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8124));

  TEST_ASSERT_EQUAL_INT(0xFF, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xF0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8.cpu.v[1] = 0xFF;
  chip8.cpu.v[2] = 0x1;
  chip8.cpu.v[15] = 0;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8124));

  TEST_ASSERT_EQUAL_INT(0x0, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0x1, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);
}

void op_8XY5_test(void) {
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;
  chip8.cpu.v[15] = 1;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8125));

  TEST_ASSERT_EQUAL_INT((uint8_t)(0xAA - 0xC0), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8.cpu.v[1] = 0xC0;
  chip8.cpu.v[2] = 0xAA;
  chip8.cpu.v[15] = 0;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8125));

  TEST_ASSERT_EQUAL_INT((uint8_t)(0xC0 - 0xAA), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xAA, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);
}

void op_8XY6_test(void) {
  chip8.quirks.shifting = 0;

  chip8.cpu.v[2] = 0x03;
  chip8.cpu.v[15] = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8126));
  TEST_ASSERT_EQUAL_INT(0x03 >> 1, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

  chip8.cpu.v[2] = 0x04;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8126));
  TEST_ASSERT_EQUAL_INT(0x04 >> 1, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8.cpu.v[0xF] = 0x07;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8FF6));
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[0xF]);

  chip8.quirks.shifting = 1;

  chip8.cpu.v[1] = 0x03;
  chip8.cpu.v[15] = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8126));
  TEST_ASSERT_EQUAL_INT(0x03 >> 1, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

  chip8.cpu.v[1] = 0x04;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8126));
  TEST_ASSERT_EQUAL_INT(0x04 >> 1, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);
}

void op_8XY7_test(void) {
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xC0;
  chip8.cpu.v[15] = 0;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8127));

  TEST_ASSERT_EQUAL_INT((uint8_t)(0xC0 - 0xAA), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xC0, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

  chip8.cpu.v[1] = 0xC0;
  chip8.cpu.v[2] = 0xAA;
  chip8.cpu.v[15] = 1;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8127));

  TEST_ASSERT_EQUAL_INT((uint8_t)(0xAA - 0xC0), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0xAA, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);
}

void op_8XYE_test(void) {
  chip8.quirks.shifting = 0;

  chip8.cpu.v[2] = 0x03;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x812E));
  TEST_ASSERT_EQUAL_INT((uint8_t)(0x03 << 1), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8.cpu.v[2] = 0x83;
  chip8.cpu.v[15] = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x812E));
  TEST_ASSERT_EQUAL_INT((uint8_t)(0x83 << 1), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

  chip8.cpu.v[0xF] = 0x80;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8FFE));
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[0xF]);

  chip8.quirks.shifting = 1;

  chip8.cpu.v[1] = 0x03;
  chip8.cpu.v[15] = 1;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x812E));
  TEST_ASSERT_EQUAL_INT((uint8_t)(0x03 << 1), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.v[15]);

  chip8.cpu.v[1] = 0x83;
  chip8.cpu.v[15] = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x812E));
  TEST_ASSERT_EQUAL_INT((uint8_t)(0x83 << 1), chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);
}

void op_ANNN_test(void) {
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xAABC));
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.i);
}

void op_BNNN_test(void) {
  chip8.quirks.jumping = 0;
  chip8.cpu.v[0] = 0x30;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xB333));
  TEST_ASSERT_EQUAL_INT(0x333 + 0x30, chip8.cpu.pc);

  chip8.cpu.v[0] = 0x30;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xBFFF));
  TEST_ASSERT_EQUAL_INT(0x2F, chip8.cpu.pc);

  chip8.quirks.jumping = 1;

  chip8.cpu.v[5] = 0x30;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xB533));
  TEST_ASSERT_EQUAL_INT(0x533 + 0x30, chip8.cpu.pc);

  chip8.cpu.v[0xF] = 0x30;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xBFFF));
  TEST_ASSERT_EQUAL_INT(0x2F, chip8.cpu.pc);
}

void op_CXNN_test(void) {
  chip8.cpu.seed = 0xDEADBEEFu;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xC5AA));
  TEST_ASSERT_EQUAL_INT(162, chip8.cpu.v[5]);
}

void op_DXYN_draw_test(void) {

  chip8.quirks.display_wait = 1;
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;
  chip8.display.framebuffer_is_dirty = false;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);

  TEST_ASSERT_EQUAL_INT(1, chip8.display.framebuffer_is_dirty);
}

void op_DXYN_erase_test(void) {

  chip8.quirks.display_wait = 1;
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;


  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));

  TEST_ASSERT_EQUAL_HEX8(0x1, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);
}

void op_DXYN_prevents_memory_corruption_test(void) {

  chip8.quirks.display_wait = 1;
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 30;
  Chip8 snapshot = chip8;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));

  memset(&chip8.display, 0, sizeof(Chip8Display));
  TEST_ASSERT_EQUAL_MEMORY(&snapshot, &chip8, sizeof(Chip8));
}

void op_DXYN_prevents_overflow_x_test(void) {

  chip8.quirks.display_wait = 1;
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.v[0] = 68;
  chip8.cpu.v[1] = 4;
  chip8.cpu.i = 0x50;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));

  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);
}

void op_DXYN_prevents_memory_overread_test(void) {

  chip8.quirks.display_wait = 1;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;

  chip8.cpu.i = MEMORY_SIZE - 5;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS_VBLANK, c8i_decode(&chip8, 0xD015));

  chip8.cpu.i = MEMORY_SIZE - 1;
  TEST_ASSERT_EQUAL_INT(OP_ERR_DXYN_OUT_RAM, c8i_decode(&chip8, 0xD015));

  chip8.cpu.i = MEMORY_SIZE;
  chip8.state = CHIP8_STATE_RUNNING;
  chip8.error_code = CHIP8_ERR_NONE;
  TEST_ASSERT_EQUAL_INT(OP_ERR_DXYN_OUT_RAM, c8i_decode(&chip8, 0xD015));
}

void op_DXYN_display_wait_off_test(void) {
  chip8.quirks.display_wait = 0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xD015));
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xD015));
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xD015));
}

void op_3XNN_test(void) {
  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x31AA));
  TEST_ASSERT_EQUAL_UINT16(602, chip8.cpu.pc);

  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xFF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x31AA));
  TEST_ASSERT_EQUAL_UINT16(600, chip8.cpu.pc);
}

void op_4XNN_test(void) {
  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x41AA));
  TEST_ASSERT_EQUAL_UINT16(600, chip8.cpu.pc);

  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xFF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x41AA));
  TEST_ASSERT_EQUAL_UINT16(602, chip8.cpu.pc);
}

void op_5XY0_test(void) {
  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xAA;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x5120));
  TEST_ASSERT_EQUAL_UINT16(602, chip8.cpu.pc);

  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xFF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x5120));
  TEST_ASSERT_EQUAL_UINT16(600, chip8.cpu.pc);
}

void op_9XY0_test(void) {
  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xAA;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x9120));
  TEST_ASSERT_EQUAL_UINT16(600, chip8.cpu.pc);

  chip8.cpu.pc = 600;
  chip8.cpu.v[1] = 0xAA;
  chip8.cpu.v[2] = 0xFF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x9120));
  TEST_ASSERT_EQUAL_UINT16(602, chip8.cpu.pc);
}

void op_FX07_test(void) {
  chip8.cpu.delay_timer = 200;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF107));
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.delay_timer);
}

void op_FX15_test(void) {
  chip8.cpu.v[1] = 200;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF115));
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.delay_timer);
}

void op_FX18_test(void) {
  chip8.cpu.v[1] = 200;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF118));
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(200, chip8.cpu.sound_timer);
}

void op_FX1E_test(void) {
  chip8.cpu.v[15] = 1;
  chip8.cpu.v[5] = 0xAA;
  chip8.cpu.i = 0x300;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF51E));
  TEST_ASSERT_EQUAL_INT(0x3AA, chip8.cpu.i);
  TEST_ASSERT_EQUAL_INT(0xAA, chip8.cpu.v[5]);
  TEST_ASSERT_EQUAL_INT(1, chip8.cpu.v[15]);

  chip8_init(&chip8);

  chip8.cpu.v[15] = 0;
  chip8.cpu.v[5] = 0x1;
  chip8.cpu.i = 0xFFF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF51E));
  TEST_ASSERT_EQUAL_INT(0x0, chip8.cpu.i);
  TEST_ASSERT_EQUAL_INT(0x0, chip8.cpu.v[15]);
}

void op_FX29_test(void) {
  chip8.cpu.v[0] = 0xAB;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF029));
  TEST_ASSERT_EQUAL_INT(0x50 + 0xB * 5, chip8.cpu.i);

  chip8_init(&chip8);

  chip8.cpu.v[15] = 0xCF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xFF29));
  TEST_ASSERT_EQUAL_INT(0x50 + 0xF * 5, chip8.cpu.i);
}

void op_FX33_test(void) {
  chip8.cpu.v[5] = 137;
  chip8.cpu.i = 1000;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF533));
  TEST_ASSERT_EQUAL_INT(chip8.memory.ram[1000], 1);
  TEST_ASSERT_EQUAL_INT(chip8.memory.ram[1001], 3);
  TEST_ASSERT_EQUAL_INT(chip8.memory.ram[1002], 7);

  chip8.cpu.i = 4094;
  TEST_ASSERT_EQUAL_INT(OP_ERR_I_OUT_RAM, c8i_decode(&chip8, 0xF533));
}

void op_FX55_test(void) {
  chip8.quirks.memory = 1;
  chip8.cpu.v[0] = 0x50;
  chip8.cpu.v[1] = 0x60;
  chip8.cpu.v[2] = 0x70;
  chip8.cpu.v[3] = 0x80;
  chip8.cpu.i = 0x300;
  int i_copy = chip8.cpu.i;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF355));

  TEST_ASSERT_EQUAL_INT(0x50, chip8.memory.ram[i_copy]);
  TEST_ASSERT_EQUAL_INT(0x60, chip8.memory.ram[i_copy + 1]);
  TEST_ASSERT_EQUAL_INT(0x70, chip8.memory.ram[i_copy + 2]);
  TEST_ASSERT_EQUAL_INT(0x80, chip8.memory.ram[i_copy + 3]);

  chip8_init(&chip8);
  chip8.cpu.i = MEMORY_SIZE - 5;
  TEST_ASSERT_EQUAL_INT(OP_ERR_I_OUT_RAM, c8i_decode(&chip8, 0xFF55));


  chip8_init(&chip8);
  chip8.quirks.memory = 0;
  chip8.cpu.i = 0x300;
  i_copy = chip8.cpu.i;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF355));
  TEST_ASSERT_EQUAL_INT(i_copy, chip8.cpu.i);
}

void op_FX65_test(void) {
  chip8.quirks.memory = 1;
  chip8.cpu.i = 0x300;
  int i_copy = chip8.cpu.i;

  chip8.memory.ram[i_copy] = 0x50;
  chip8.memory.ram[i_copy + 1] = 0x60;
  chip8.memory.ram[i_copy + 2] = 0x70;
  chip8.memory.ram[i_copy + 3] = 0x80;

  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF365));

  TEST_ASSERT_EQUAL_INT(0x50, chip8.cpu.v[0]);
  TEST_ASSERT_EQUAL_INT(0x60, chip8.cpu.v[1]);
  TEST_ASSERT_EQUAL_INT(0x70, chip8.cpu.v[2]);
  TEST_ASSERT_EQUAL_INT(0x80, chip8.cpu.v[3]);

  chip8_init(&chip8);
  chip8.cpu.i = MEMORY_SIZE - 5;
  TEST_ASSERT_EQUAL_INT(OP_ERR_I_OUT_RAM, c8i_decode(&chip8, 0xFF65));


  chip8_init(&chip8);
  chip8.quirks.memory = 0;
  chip8.cpu.i = 0x300;
  i_copy = chip8.cpu.i;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xF365));
  TEST_ASSERT_EQUAL_INT(i_copy, chip8.cpu.i);
}

void op_EX9E_test(void) {
  chip8.keyboard.keys = 0x8000;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0xF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x1;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x20;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0xFA80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0xFA80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x57;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE59E));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);
}

void op_EXA1_test(void) {
  chip8.keyboard.keys = 0x8000;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0xF;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x1;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0x20;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(502, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0xFA80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x7;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0xFA80;
  chip8.cpu.pc = 500;
  chip8.cpu.v[5] = 0x57;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xE5A1));
  TEST_ASSERT_EQUAL_INT(500, chip8.cpu.pc);
}

void op_FX0A_test(void) {
  chip8.keyboard.keys = 0;
  TEST_ASSERT_EQUAL_INT(OP_WAIT_KEY, c8i_decode(&chip8, 0xFA0A));
  TEST_ASSERT_EQUAL_HEX16(ROM_START_ADDR - OPCODE_SIZE, chip8.cpu.pc);

  chip8_init(&chip8);

  chip8.keyboard.keys = 0xCCCC;
  TEST_ASSERT_EQUAL_INT(OP_WAIT_KEY, c8i_decode(&chip8, 0xFA0A));
  chip8.cpu.pc += OPCODE_SIZE;
  TEST_ASSERT_EQUAL_INT(OP_WAIT_KEY, c8i_decode(&chip8, 0xFA0A));
  chip8.cpu.pc += OPCODE_SIZE;
  TEST_ASSERT_EQUAL_INT(OP_WAIT_KEY, c8i_decode(&chip8, 0xFA0A));
  TEST_ASSERT_EQUAL_INT(2, chip8.keyboard.last_key);
  TEST_ASSERT_EQUAL_HEX16(ROM_START_ADDR - OPCODE_SIZE, chip8.cpu.pc);
  TEST_ASSERT_EQUAL_INT(0x0, chip8.cpu.v[0xA]);
  chip8.keyboard.keys = 0x0;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0xFA0A));
  TEST_ASSERT_EQUAL_INT(0x2, chip8.cpu.v[0xA]);
}

void chip8_decrease_timers_test(void) {
  ASSERT_NO_CRASH(chip8_decrease_timers(&chip8));

  chip8.cpu.sound_timer = 200;
  chip8.cpu.delay_timer = 100;
  chip8_decrease_timers(&chip8);
  TEST_ASSERT_EQUAL_INT(199, chip8.cpu.sound_timer);
  TEST_ASSERT_EQUAL_INT(99, chip8.cpu.delay_timer);

  chip8_init(&chip8);

  chip8_decrease_timers(&chip8);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.sound_timer);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.delay_timer);
}

void chip8_is_beep_test(void) {
  ASSERT_NO_CRASH(chip8_is_beep(NULL));
  TEST_ASSERT_EQUAL_INT(0, chip8_is_beep(&chip8));
  chip8.cpu.sound_timer = 5;
  TEST_ASSERT_EQUAL_INT(1, chip8_is_beep(&chip8));
}

void chip8_send_keyboard_test(void) {
  chip8.state = CHIP8_STATE_WAITING_INPUT;
  uint8_t keyboard[16] = {0};
  keyboard[0] = 1;
  keyboard[7] = 121;
  keyboard[15] = 255;
  chip8_send_keyboard(&chip8, keyboard);
  TEST_ASSERT_EQUAL_HEX(0x8081, chip8.keyboard.keys);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);
}

void c8i_decode_handles_unknown_opcodes_test(void) {
  TEST_ASSERT_EQUAL_INT(OP_ERR_UNKNOWN, c8i_decode(&chip8, 0x5123));
  TEST_ASSERT_EQUAL_INT(OP_ERR_UNKNOWN, c8i_decode(&chip8, 0x912F));
  TEST_ASSERT_EQUAL_INT(OP_ERR_UNKNOWN, c8i_decode(&chip8, 0x8128));
  TEST_ASSERT_EQUAL_INT(OP_ERR_UNKNOWN, c8i_decode(&chip8, 0xE1FF));
  TEST_ASSERT_EQUAL_INT(OP_ERR_UNKNOWN, c8i_decode(&chip8, 0xF111));
}

void c8i_fetch_test(void) {
  uint16_t pc_init = chip8.cpu.pc;

  chip8.memory.ram[pc_init] = 0xAA;
  chip8.memory.ram[pc_init + 1] = 0xAB;
  chip8.memory.ram[pc_init + 2] = 0xBC;
  chip8.memory.ram[pc_init + 3] = 0xCD;
  chip8.memory.ram[pc_init + 4] = 0xDE;
  chip8.memory.ram[pc_init + 5] = 0xEF;

  TEST_ASSERT_EQUAL_UINT16(0xAAAB, c8i_fetch(&chip8));
  TEST_ASSERT_EQUAL_UINT16(0xBCCD, c8i_fetch(&chip8));
  TEST_ASSERT_EQUAL_UINT16(0xDEEF, c8i_fetch(&chip8));

  TEST_ASSERT_EQUAL_UINT16(pc_init + 6, chip8.cpu.pc);
}

void c8i_fetch_prevents_memory_overread_test(void) {
  chip8.cpu.pc = MEMORY_SIZE - 2;
  c8i_fetch(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, chip8.error_code);

  chip8.cpu.pc = MEMORY_SIZE - 1;
  TEST_ASSERT_EQUAL_UINT16(0x0, c8i_fetch(&chip8));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_PC_OUT_RAM, chip8.error_code);
}

void c8i_fetch_preserves_existing_fatal_error_test(void) {
  chip8.state = CHIP8_STATE_FATAL;
  chip8.error_code = 99;
  chip8.cpu.pc = MEMORY_SIZE - 1;

  c8i_fetch(&chip8);
  TEST_ASSERT_EQUAL_INT(99, chip8.error_code);
}

void chip8_tick_handles_NULL_correctly_test(void) {
  ASSERT_NO_CRASH(chip8_tick(NULL));
}

void chip8_tick_executes_fetch_and_decode_test(void) {
  chip8.memory.ram[chip8.cpu.pc] = 0x61;
  chip8.memory.ram[chip8.cpu.pc + 1] = 0xAB;
  uint16_t pc_copy = chip8.cpu.pc;

  chip8_tick(&chip8);

  TEST_ASSERT_EQUAL_UINT16(pc_copy + 2, chip8.cpu.pc);
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
}

void chip8_tick_respects_chip8_state_test(void) {

  uint16_t pc_copy = chip8.cpu.pc;
  chip8_tick(&chip8);
  TEST_ASSERT_EQUAL_UINT16(pc_copy + 2, chip8.cpu.pc);

  chip8.state = CHIP8_STATE_FATAL;
  chip8_tick(&chip8);
  TEST_ASSERT_EQUAL_UINT16(pc_copy + 2, chip8.cpu.pc);

  chip8_init(&chip8);
  chip8.cpu.i = MEMORY_SIZE;
  chip8.memory.ram[chip8.cpu.pc] = 0xD0;
  chip8.memory.ram[chip8.cpu.pc + 1] = 0x15;
  pc_copy = chip8.cpu.pc;

  chip8_tick(&chip8);

  TEST_ASSERT_EQUAL_UINT16(pc_copy + 2, chip8.cpu.pc);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_DXYN_CORRUPTION, chip8.error_code);
}

void chip8_update_framebuffer_test(void) {
  ASSERT_NO_CRASH(chip8_update_framebuffer(NULL));

  chip8.display.vram[0]  = 0x8000000100000001;
  chip8.display.vram[15] = 0x8000000100000001;
  chip8.display.vram[31] = 0x8000000100000001;
  chip8.display.framebuffer_is_dirty = 1;

  chip8_update_framebuffer(&chip8);

  TEST_ASSERT_EQUAL_INT(0, chip8.display.framebuffer_is_dirty);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[0][0]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[0][31]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[0][63]);

  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[15][0]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[15][31]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[15][63]);

  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[31][0]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[31][31]);
  TEST_ASSERT_EQUAL_UINT8(255, chip8.display.framebuffer[31][63]);

  TEST_ASSERT_EQUAL_UINT8(0, chip8.display.framebuffer[15][1]);
  TEST_ASSERT_EQUAL_UINT8(0, chip8.display.framebuffer[15][30]);
  TEST_ASSERT_EQUAL_UINT8(0, chip8.display.framebuffer[15][32]);
  TEST_ASSERT_EQUAL_UINT8(0, chip8.display.framebuffer[15][62]);
}


void chip8_update_framebuffer_respects_is_dirty_flag_test(void) {
  chip8.display.vram[0]  = 0x8000000100000001;
  chip8.display.vram[15] = 0x8000000100000001;
  chip8.display.vram[31] = 0x8000000100000001;

  memset(chip8.display.framebuffer, 0, sizeof(chip8.display.framebuffer));
  framebuffer_t empty_buffer = {0};
  chip8.display.framebuffer_is_dirty = 0;

  chip8_update_framebuffer(&chip8);
  TEST_ASSERT_EQUAL_MEMORY(empty_buffer, chip8.display.framebuffer, sizeof(chip8.display.framebuffer));
}

void chip8_is_framebuffer_dirty_test(void) {
  ASSERT_NO_CRASH(chip8_is_framebuffer_dirty(NULL));

  TEST_ASSERT_EQUAL_INT(0, chip8_is_framebuffer_dirty(&chip8));

  chip8.display.framebuffer_is_dirty = 1;
  TEST_ASSERT_EQUAL_INT(1, chip8_is_framebuffer_dirty(&chip8));
}

void chip8_load_rom_test(void) {
  uint8_t mock_rom[] = {0x00, 0x0E, 0xA2, 0xA2};
  uint8_t mock_rom_empty[] = {0x00, 0x00, 0x00, 0x00};
  size_t mock_rom_size = sizeof(mock_rom);
  Chip8Error err = CHIP8_ERR_NONE;

  err = chip8_load_rom(&chip8, mock_rom, mock_rom_size);

  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, err);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);
  TEST_ASSERT_EQUAL_MEMORY(mock_rom, &chip8.memory.ram[0x200], mock_rom_size);

  chip8_init(&chip8);

  err = chip8_load_rom(NULL, mock_rom, mock_rom_size);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NOT_FOUND, err);

  chip8_init(&chip8);

  err = chip8_load_rom(&chip8, NULL, mock_rom_size);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_ROM_INVALID, err);
  TEST_ASSERT_EQUAL_MEMORY(mock_rom_empty, &chip8.memory.ram[0x200], mock_rom_size);

  chip8_init(&chip8);

  err = chip8_load_rom(&chip8, mock_rom, MEMORY_SIZE - ROM_START_ADDR + 1);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_ROM_TOO_BIG, err);
  TEST_ASSERT_EQUAL_MEMORY(mock_rom_empty, &chip8.memory.ram[0x200], mock_rom_size);
}

void chip8_crc32_test(void) {
  ASSERT_NO_CRASH(chip8_crc32(NULL, 0));

  uint8_t test_data[] = "123456789";
  uint32_t hash = chip8_crc32(test_data, sizeof(test_data) - 1);
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926, hash);
}

void chip8_get_status_test(void) {
  chip8.state = CHIP8_STATE_FATAL;
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8_get_status(&chip8));

  ASSERT_NO_CRASH(chip8_get_status(NULL));
}

void chip8_get_error_code_test(void) {
  chip8.error_code = CHIP8_ERR_UNKNOWN_OPCODE;
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN_OPCODE, chip8_get_error_code(&chip8));

  ASSERT_NO_CRASH(chip8_get_error_code(NULL));
}

void chip8_get_error_message_test(void) {
  TEST_ASSERT_NOT_NULL(chip8_get_error_message(999));
  TEST_ASSERT_NOT_NULL(chip8_get_error_message(CHIP8_ERR_NONE));
  TEST_ASSERT_NOT_NULL(chip8_get_error_message(CHIP8_ERR_PC_OUT_RAM));
  TEST_ASSERT_NOT_NULL(chip8_get_error_message(CHIP8_ERR_DXYN_CORRUPTION));
  TEST_ASSERT_NOT_NULL(chip8_get_error_message(CHIP8_ERR_UNKNOWN_OPCODE));
}

void chip8_get_current_error_message_test(void) {
  ASSERT_NO_CRASH(chip8_get_current_error_message(NULL));
  TEST_ASSERT_NULL(chip8_get_current_error_message(NULL));
}

void c8i_assert_decode_success_test(void) {
  ASSERT_NO_CRASH(c8i_assert_decode_success(NULL, OP_SUCCESS));

  chip8.state = CHIP8_STATE_FATAL;
  chip8.error_code = 99;
  c8i_assert_decode_success(&chip8, OP_ERR_UNKNOWN);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(99, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, c8i_assert_decode_success(&chip8, OP_SUCCESS));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN_OPCODE, c8i_assert_decode_success(&chip8, OP_ERR_UNKNOWN));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN_OPCODE, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_UNDERFLOW, c8i_assert_decode_success(&chip8, OP_ERR_STACK_UNDERFLOW));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_UNDERFLOW, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_OVERFLOW, c8i_assert_decode_success(&chip8, OP_ERR_STACK_OVERFLOW));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_OVERFLOW, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, c8i_assert_decode_success(&chip8, OP_ERR_I_OUT_RAM));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, c8i_assert_decode_success(&chip8, 99));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, c8i_assert_decode_success(&chip8, OP_ERR_I_OUT_RAM));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, chip8.error_code);

  TEST_ASSERT_EQUAL_INT(10, CHIP8_ERR_LAST);
}

void c8i_panic_test(void) {
  ASSERT_NO_CRASH(c8i_panic(NULL, CHIP8_ERR_UNKNOWN));

  c8i_panic(&chip8, CHIP8_ERR_NONE);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);

  chip8_init(&chip8);
  c8i_panic(&chip8, 99);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);

  chip8_init(&chip8);
  c8i_panic(&chip8, CHIP8_ERR_STACK_UNDERFLOW);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_UNDERFLOW, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);

  chip8_init(&chip8);
  chip8.error_code = CHIP8_ERR_STACK_OVERFLOW;
  chip8.state = CHIP8_STATE_FATAL;
  c8i_panic(&chip8, CHIP8_ERR_STACK_UNDERFLOW);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_OVERFLOW, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);

  chip8_init(&chip8);
  c8i_panic(&chip8, -2);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, chip8.error_code);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
}

void chip8_set_seed_test(void) {
  ASSERT_NO_CRASH(chip8_set_seed(NULL, 0x1));
  TEST_ASSERT_EQUAL_INT(0, chip8_set_seed(&chip8, 0));
  TEST_ASSERT_EQUAL_INT(1, chip8_set_seed(&chip8, 0xABABABAB));
  TEST_ASSERT_EQUAL_INT(0xABABABAB, chip8.cpu.seed);
}

void chip8_should_tick_test(void) {
  ASSERT_NO_CRASH(chip8_should_tick(NULL));

  chip8.state = CHIP8_STATE_RUNNING,
  TEST_ASSERT_EQUAL_INT(1, chip8_should_tick(&chip8));

  chip8.state = CHIP8_STATE_PAUSED,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_tick(&chip8));

  chip8.state = CHIP8_STATE_WAITING_INPUT,
  TEST_ASSERT_EQUAL_INT(1, chip8_should_tick(&chip8));

  chip8.state = CHIP8_STATE_STOPPED,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_tick(&chip8));

  chip8.state = CHIP8_STATE_FATAL,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_tick(&chip8));

  chip8.state = 99,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_tick(&chip8));
}

void chip8_should_terminate_test(void) {
  ASSERT_NO_CRASH(chip8_should_terminate(NULL));

  chip8.state = CHIP8_STATE_RUNNING,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_terminate(&chip8));

  chip8.state = CHIP8_STATE_PAUSED,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_terminate(&chip8));

  chip8.state = CHIP8_STATE_WAITING_INPUT,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_terminate(&chip8));

  chip8.state = CHIP8_STATE_STOPPED,
  TEST_ASSERT_EQUAL_INT(0, chip8_should_terminate(&chip8));

  chip8.state = CHIP8_STATE_FATAL,
  TEST_ASSERT_EQUAL_INT(1, chip8_should_terminate(&chip8));

  chip8.state = 99,
  TEST_ASSERT_EQUAL_INT(1, chip8_should_terminate(&chip8));
}

void chip8_set_quirks_test(void) {
  ASSERT_NO_CRASH(chip8_set_quirks(NULL, 1));

  chip8_set_quirks(&chip8, 0x38);
  TEST_ASSERT_EQUAL_INT(1, chip8.quirks.clipping);
  TEST_ASSERT_EQUAL_INT(1, chip8.quirks.shifting);
  TEST_ASSERT_EQUAL_INT(1, chip8.quirks.jumping);
}

void ibm_logo_test(void) {

  FILE *rom = fopen("./tests/roms/2-ibm-logo.ch8", "rb");
  fseek(rom, 0, SEEK_END);
  size_t rom_size = ftell(rom);
  rewind(rom);
  uint8_t *rom_buffer = malloc(rom_size);
  fread(rom_buffer, sizeof(uint8_t), rom_size, rom);
  fclose(rom);
  chip8_load_rom(&chip8, rom_buffer, rom_size);
  free(rom_buffer);

  for (int tick = 0; tick < 20; tick++) {
    chip8_timers_tick(&chip8);
    chip8_tick(&chip8);
  }

  const framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_ibm_logo.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(framebuffer_t));
}

void corax_plus_test() {

  FILE *rom = fopen("./tests/roms/3-corax+.ch8", "rb");
  fseek(rom, 0, SEEK_END);
  size_t rom_size = ftell(rom);
  rewind(rom);
  uint8_t *rom_buffer = malloc(rom_size);
  fread(rom_buffer, sizeof(uint8_t), rom_size, rom);
  fclose(rom);
  chip8_load_rom(&chip8, rom_buffer, rom_size);
  free(rom_buffer);

  for (int tick = 0; tick < 306; tick++) {
    chip8_timers_tick(&chip8);
    chip8_tick(&chip8);
  }

  const framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_corax+.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(framebuffer_t));
}

void flags_test(void) {
  FILE *rom = fopen("./tests/roms/4-flags.ch8", "rb");
  fseek(rom, 0, SEEK_END);
  size_t rom_size = ftell(rom);
  rewind(rom);
  uint8_t *rom_buffer = malloc(rom_size);
  fread(rom_buffer, sizeof(uint8_t), rom_size, rom);
  fclose(rom);
  chip8_load_rom(&chip8, rom_buffer, rom_size);
  free(rom_buffer);

  for (int tick = 0; tick < 952; tick++) {
    chip8_timers_tick(&chip8);
    chip8_tick(&chip8);
  }

  const framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_flags.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(framebuffer_t));
}


int main(int argc, char *argv[]) {
  UNITY_BEGIN();

  RUN_TEST(op_00E0_test);
  RUN_TEST(op_00EE_test);
  RUN_TEST(op_1NNN_test);
  RUN_TEST(op_2NNN_test);
  RUN_TEST(op_6XNN_test);
  RUN_TEST(op_7XNN_test);

  RUN_TEST(op_8XY0_test);
  RUN_TEST(op_8XY1_test);
  RUN_TEST(op_8XY2_test);
  RUN_TEST(op_8XY3_test);
  RUN_TEST(op_8XY4_test);
  RUN_TEST(op_8XY5_test);
  RUN_TEST(op_8XY6_test);
  RUN_TEST(op_8XY7_test);
  RUN_TEST(op_8XYE_test);

  RUN_TEST(op_ANNN_test);
  RUN_TEST(op_BNNN_test);
  RUN_TEST(op_CXNN_test);

  RUN_TEST(op_DXYN_draw_test);
  RUN_TEST(op_DXYN_erase_test);
  RUN_TEST(op_DXYN_prevents_memory_corruption_test);
  RUN_TEST(op_DXYN_prevents_overflow_x_test);
  RUN_TEST(op_DXYN_prevents_memory_overread_test);
  RUN_TEST(op_DXYN_display_wait_off_test);

  RUN_TEST(op_3XNN_test);
  RUN_TEST(op_4XNN_test);
  RUN_TEST(op_5XY0_test);
  RUN_TEST(op_9XY0_test);

  RUN_TEST(op_FX07_test);
  RUN_TEST(op_FX15_test);
  RUN_TEST(op_FX18_test);
  RUN_TEST(op_FX1E_test);
  RUN_TEST(op_FX29_test);
  RUN_TEST(op_FX33_test);
  RUN_TEST(op_FX55_test);
  RUN_TEST(op_FX65_test);

  RUN_TEST(op_EX9E_test);
  RUN_TEST(op_EXA1_test);
  RUN_TEST(op_FX0A_test);

  RUN_TEST(chip8_decrease_timers_test);

  RUN_TEST(chip8_is_beep_test);
  RUN_TEST(chip8_send_keyboard_test);

  RUN_TEST(c8i_decode_handles_unknown_opcodes_test);

  RUN_TEST(c8i_fetch_test);
  RUN_TEST(c8i_fetch_prevents_memory_overread_test);
  RUN_TEST(c8i_fetch_preserves_existing_fatal_error_test);

  RUN_TEST(chip8_tick_handles_NULL_correctly_test);
  RUN_TEST(chip8_tick_executes_fetch_and_decode_test);
  RUN_TEST(chip8_tick_respects_chip8_state_test);

  RUN_TEST(chip8_update_framebuffer_test);
  RUN_TEST(chip8_update_framebuffer_respects_is_dirty_flag_test);
  RUN_TEST(chip8_is_framebuffer_dirty_test);

  RUN_TEST(chip8_load_rom_test);
  RUN_TEST(chip8_crc32_test);


  RUN_TEST(chip8_get_status_test);
  RUN_TEST(chip8_get_error_code_test);
  RUN_TEST(chip8_get_error_message_test);
  RUN_TEST(chip8_get_current_error_message_test);
  RUN_TEST(c8i_assert_decode_success_test);
  RUN_TEST(c8i_panic_test);
  RUN_TEST(chip8_set_seed_test);

  RUN_TEST(chip8_should_tick_test);
  RUN_TEST(chip8_should_terminate_test);
  RUN_TEST(chip8_set_quirks_test);

  RUN_TEST(ibm_logo_test);
  RUN_TEST(corax_plus_test);
  RUN_TEST(flags_test);

  return UNITY_END();
}

