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

void op_1nnn_test(void) {
  decode(&chip8, 0x1ABC);
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.pc);
};

void op_6xnn_test(void) {
  decode(&chip8, 0x61AB);
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
}

void op_7xnn_test(void) {
  decode(&chip8, 0x71AB);
  TEST_ASSERT_EQUAL_HEX8(0xAB, chip8.cpu.v[0x1]);
  decode(&chip8, 0x71AB);
  TEST_ASSERT_EQUAL_HEX8(0x56, chip8.cpu.v[0x1]);
  TEST_ASSERT_EQUAL_HEX8(0x0, chip8.cpu.v[0xF]);
}

void op_annn_test(void) {
  decode(&chip8, 0xAABC);
  TEST_ASSERT_EQUAL_HEX16(0xABC, chip8.cpu.i);
}

int main(int argc, char *argv[]) {
  UNITY_BEGIN();
  RUN_TEST(op_1nnn_test);
  RUN_TEST(op_6xnn_test);
  RUN_TEST(op_7xnn_test);
  RUN_TEST(op_annn_test);
  return UNITY_END();
}

