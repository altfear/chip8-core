#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <ncurses.h>
#include "chip8/chip8.h"

#define TICKS_PER_FRAME 10
#define FPS 60
#define FRAME_TIME_MS (1000 / FPS)
#define ESC_KEY 27

int main(int argc, char *argv[]) {
  if (argc < 2) { fprintf(stderr, "No ROM path\n"); return EXIT_FAILURE; }

  FILE *f = fopen(argv[1], "rb");
  if (!f) { fprintf(stderr, "Failed to load rom\n"); return EXIT_FAILURE; }

  uint8_t rom_buffer[CHIP8_ROM_MAX_SIZE + 1] = {0};

  size_t read = 0;
  read = fread(rom_buffer, sizeof(uint8_t), sizeof(rom_buffer), f);
  fclose(f);
  if (!read) {
    fprintf(stderr, "Failed to load rom\n");
    return EXIT_FAILURE;
  }

  Chip8* chip8 = chip8_create();
  Chip8Error err = chip8_load_rom(chip8, rom_buffer, read);
  if (err) {
    fprintf(stderr, "%s\n", chip8_get_error_message(err));
    chip8_destroy(chip8); return EXIT_FAILURE;
  }

  initscr();
  curs_set(0);
  cbreak();
  noecho();
  nodelay(stdscr, TRUE);

  static const int keymap[16] = {
    'x', '1', '2', '3', 'q', 'w', 'e', 'a',
    's', 'd', 'z', 'c', '4', 'r', 'f', 'v'};

  while (!chip8_should_terminate(chip8)) {
    chip8_timers_tick(chip8);
    int ch = getch();
    if (ch == ESC_KEY) { break; }
    uint8_t keys[CHIP8_KEYS] = {0};

    for (int i = 0; i < CHIP8_KEYS; i++) { keys[i] = ch == keymap[i] ? 1 : 0; }
    chip8_send_keyboard(chip8, keys);

    if (chip8_is_beep(chip8)) { beep(); }

    if (chip8_should_tick(chip8)) {
      for (int i = 0; i < TICKS_PER_FRAME; i++) { chip8_tick(chip8); }

      if (chip8_is_framebuffer_dirty(chip8)) {
        chip8_framebuffer_t *screen = chip8_update_framebuffer(chip8);
        for (int i = 0; i < CHIP8_HEIGHT; i++) {
          for (int j = 0; j < CHIP8_WIDTH; j++) {
            if ((*screen)[i][j] == CHIP8_PIXEL_ON) { mvaddstr(i, j * 2, "##"); }
            else { mvaddstr(i, j * 2, "  "); }
          }
        }
        refresh();
      }
    }
    napms(FRAME_TIME_MS);
  }
  endwin();

  int exit_code = EXIT_SUCCESS;
  if (chip8_get_status(chip8) == CHIP8_STATE_FATAL) {
    fprintf(stderr, "Fatal error: %s\n", chip8_get_current_error_message(chip8));
    exit_code = EXIT_FAILURE;
  }
  chip8_destroy(chip8);
  return exit_code;
}
