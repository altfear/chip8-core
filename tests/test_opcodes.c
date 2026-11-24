#include <unity.h>
#include <string.h>

#include "chip8/chip8_internal.h"
#include "test_helpers.h"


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
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8122));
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
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, c8i_decode(&chip8, 0x8123));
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


void test_opcodes_run(void) {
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
}
