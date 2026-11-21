#include <unity.h>

#include "chip8/chip8_internal.h"
#include "test_helpers.h"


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


void c8i_handle_decode_error_test(void) {
  ASSERT_NO_CRASH(c8i_handle_decode_error(NULL, OP_SUCCESS));

  chip8.state = CHIP8_STATE_FATAL;
  chip8.error_code = 99;
  c8i_handle_decode_error(&chip8, OP_ERR_UNKNOWN);
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(99, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, c8i_handle_decode_error(&chip8, OP_SUCCESS));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_RUNNING, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_NONE, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN_OPCODE, c8i_handle_decode_error(&chip8, OP_ERR_UNKNOWN));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN_OPCODE, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_UNDERFLOW, c8i_handle_decode_error(&chip8, OP_ERR_STACK_UNDERFLOW));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_UNDERFLOW, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_OVERFLOW, c8i_handle_decode_error(&chip8, OP_ERR_STACK_OVERFLOW));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_STACK_OVERFLOW, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, c8i_handle_decode_error(&chip8, OP_ERR_I_OUT_RAM));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, c8i_handle_decode_error(&chip8, 99));
  TEST_ASSERT_EQUAL_INT(CHIP8_STATE_FATAL, chip8.state);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_UNKNOWN, chip8.error_code);

  chip8_init(&chip8);
  TEST_ASSERT_EQUAL_INT(CHIP8_ERR_I_OUT_RAM, c8i_handle_decode_error(&chip8, OP_ERR_I_OUT_RAM));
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


void c8i_decrease_timers_test(void) {
  ASSERT_NO_CRASH(c8i_decrease_timers(&chip8));

  chip8.cpu.sound_timer = 200;
  chip8.cpu.delay_timer = 100;
  c8i_decrease_timers(&chip8);
  TEST_ASSERT_EQUAL_INT(199, chip8.cpu.sound_timer);
  TEST_ASSERT_EQUAL_INT(99, chip8.cpu.delay_timer);

  chip8_init(&chip8);

  c8i_decrease_timers(&chip8);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.sound_timer);
  TEST_ASSERT_EQUAL_INT(0, chip8.cpu.delay_timer);
}


void test_api_internal_run(void) {
  RUN_TEST(c8i_decode_handles_unknown_opcodes_test);
  RUN_TEST(c8i_fetch_test);
  RUN_TEST(c8i_fetch_prevents_memory_overread_test);
  RUN_TEST(c8i_fetch_preserves_existing_fatal_error_test);
  RUN_TEST(c8i_handle_decode_error_test);
  RUN_TEST(c8i_panic_test);
  RUN_TEST(c8i_decrease_timers_test);
}
