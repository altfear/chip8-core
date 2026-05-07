#include <unity.h>
#include <string.h>
#include "chip8/cpu.h"
#include "chip8/memory.h"


Chip8 chip8;

void setUp(void) {
  memset(&chip8, 0, sizeof(Chip8));
  init_memory(&chip8);
}

void tearDown(void) {}

void op_1nnn_test(void) {
  decode(&chip8, 0x1ABC);
  TEST_ASSERT_EQUAL_UINT16(0xABC, chip8.pc);
};

int main(int argc, char *argv[]) {
  UNITY_BEGIN();
  RUN_TEST(op_1nnn_test);
  return UNITY_END();
}

