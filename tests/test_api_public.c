#include <unity.h>
#include <string.h>

#include "chip8/chip8.h"
#include "test_helpers.h"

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


void test_api_public_run(void) {
  RUN_TEST(chip8_tick_handles_NULL_correctly_test);
  RUN_TEST(chip8_tick_executes_fetch_and_decode_test);
  RUN_TEST(chip8_tick_respects_chip8_state_test);

  RUN_TEST(chip8_update_framebuffer_test);
  RUN_TEST(chip8_update_framebuffer_respects_is_dirty_flag_test);
  RUN_TEST(chip8_is_framebuffer_dirty_test);

  RUN_TEST(chip8_load_rom_test);
  RUN_TEST(chip8_crc32_test);
  RUN_TEST(chip8_decrease_timers_test);
  RUN_TEST(chip8_is_beep_test);
  RUN_TEST(chip8_send_keyboard_test);
  RUN_TEST(chip8_get_status_test);
  RUN_TEST(chip8_get_error_code_test);
  RUN_TEST(chip8_get_error_message_test);
  RUN_TEST(chip8_get_current_error_message_test);
  RUN_TEST(chip8_set_seed_test);

  RUN_TEST(chip8_should_tick_test);
  RUN_TEST(chip8_should_terminate_test);
  RUN_TEST(chip8_set_quirks_test);
}
