#include <unity.h>
#include <string.h>

#include "chip8/cpu.h"
#include "chip8/memory.h"
#include "chip8/types.h"


Chip8 chip8;

void setUp(void) {
  memset(&chip8, 0, sizeof(Chip8));
  init_memory(&chip8.memory);
}

void tearDown(void) {}

void op_1NNN_test(void) {
  decode(&chip8, 0x1ABC);
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.pc);
}

void op_6XNN_test(void) {
  decode(&chip8, 0x61AB);
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
}

void op_7XNN_test(void) {
  decode(&chip8, 0x71AB);
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
  decode(&chip8, 0x71AB);
  TEST_ASSERT_EQUAL_HEX8(0x56, chip8.cpu.v[0x1]);
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
}

void op_ANNN_test(void) {
  decode(&chip8, 0xAABC);
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.i);
}

void op_DXYN_draw_test(void) {
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;

  decode(&chip8, 0xD015);
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);
}

void op_DXYN_erase_test(void) {
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;

  decode(&chip8, 0xD015);
  decode(&chip8, 0xD015);
  TEST_ASSERT_EQUAL_HEX8(0x1, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);
}

void op_DXYN_memory_corruption_test(void) {
  chip8.cpu.i = 0x50;
  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 30;
  Chip8 snapshot = chip8;

  decode(&chip8, 0xD015);

  memset(&chip8.display, 0, sizeof(Chip8Display));
  TEST_ASSERT_EQUAL_MEMORY(&snapshot, &chip8, sizeof(Chip8));
}

void op_DXYN_overflow_x_test(void) {
  chip8.cpu.v[0xF] = 0x1;
  chip8.cpu.v[0] = 68;
  chip8.cpu.v[1] = 4;
  chip8.cpu.i = 0x50;

  decode(&chip8, 0xD015);
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[3]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[4]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[5]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[6]);
  TEST_ASSERT_EQUAL_HEX64(0x0900000000000000, chip8.display.vram[7]);
  TEST_ASSERT_EQUAL_HEX64(0x0F00000000000000, chip8.display.vram[8]);
  TEST_ASSERT_EQUAL_HEX64(0x0000000000000000, chip8.display.vram[9]);
}

void op_DXYN_memory_overread(void) {

  chip8.cpu.v[0] = 4;
  chip8.cpu.v[1] = 4;

  chip8.cpu.i = MEMORY_SIZE - 5;
  TEST_ASSERT_EQUAL_INT(OP_SUCCESS, decode(&chip8, 0xD015));

  chip8.cpu.i = MEMORY_SIZE - 1;
  TEST_ASSERT_EQUAL_INT(OP_DXYN_CLIPPED, decode(&chip8, 0xD015));

  chip8.cpu.i = MEMORY_SIZE;
  TEST_ASSERT_EQUAL_INT(OP_DXYN_OUT_OF_BOUNDS, decode(&chip8, 0xD015));
}

int main(int argc, char *argv[]) {
  UNITY_BEGIN();
  RUN_TEST(op_1NNN_test);
  RUN_TEST(op_6XNN_test);
  RUN_TEST(op_7XNN_test);
  RUN_TEST(op_ANNN_test);

  RUN_TEST(op_DXYN_draw_test);
  RUN_TEST(op_DXYN_erase_test);
  RUN_TEST(op_DXYN_memory_corruption_test);
  RUN_TEST(op_DXYN_overflow_x_test);
  RUN_TEST(op_DXYN_memory_overread);
  return UNITY_END();
}

