#include <unity.h>
#include <stdlib.h>

#include "test_helpers.h"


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

  chip8_framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_ibm_logo.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(chip8_framebuffer_t));
}


void corax_plus_test(void) {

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

  chip8_framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_corax+.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(chip8_framebuffer_t));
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

  chip8_framebuffer_t* fb_from_core = chip8_update_framebuffer(&chip8);

  uint8_t fb_test_dump[2048];
  FILE* f = fopen("./tests/dumps/fb_flags.dump", "rb");
  TEST_ASSERT_NOT_NULL(f);
  fread(fb_test_dump, 1, 2048, f);
  fclose(f);

  TEST_ASSERT_EQUAL_MEMORY(fb_test_dump, fb_from_core, sizeof(chip8_framebuffer_t));
}


void test_integration_run(void) {
  RUN_TEST(ibm_logo_test);
  RUN_TEST(corax_plus_test);
  RUN_TEST(flags_test);
}

