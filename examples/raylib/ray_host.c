#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <raylib.h>
#include "chip8/chip8.h"

#define SCALE 15
#define TICKS_PER_FRAME 10
#define FPS 60

int main(int argc, char *argv[]) {
  if (argc < 2) { fprintf(stderr, "No ROM path\n"); return EXIT_FAILURE; }

  int bytes_read = 0;
  uint8_t *rom_buffer = LoadFileData(argv[1], &bytes_read);
  if (!rom_buffer) { fprintf(stderr, "Failed to load rom\n"); return EXIT_FAILURE; }

  Chip8* chip8 = chip8_create();
  if (!chip8) {
    fprintf(stderr, "Failed to allocate memory\n");
    UnloadFileData(rom_buffer);
    return EXIT_FAILURE;
  }

  Chip8Error err = chip8_load_rom(chip8, rom_buffer, (size_t)bytes_read);
  UnloadFileData(rom_buffer);
  if (err) {
    fprintf(stderr, "%s\n", chip8_get_error_message(err));
    chip8_destroy(chip8); return EXIT_FAILURE;
  }

  InitWindow(CHIP8_WIDTH * SCALE, CHIP8_HEIGHT * SCALE, "ray_host");
  SetTargetFPS(FPS);

  Texture2D framebuffer_texture = LoadTextureFromImage((Image){
    .width = CHIP8_WIDTH,
    .height = CHIP8_HEIGHT,
    .mipmaps = 1,
    .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});

  SetTextureFilter(framebuffer_texture, TEXTURE_FILTER_POINT);

  static const KeyboardKey keymap[CHIP8_KEYS] = {
    KEY_X, KEY_ONE, KEY_TWO, KEY_THREE, KEY_Q, KEY_W, KEY_E, KEY_A,
    KEY_S, KEY_D, KEY_Z, KEY_C, KEY_FOUR, KEY_R, KEY_F, KEY_V};
  uint8_t keys[CHIP8_KEYS] = {0};

  InitAudioDevice();
  Sound beep_sound = LoadSound("assets/beep.wav");

  while (!WindowShouldClose() && !chip8_should_terminate(chip8)) {
    chip8_timers_tick(chip8);

    for (int i = 0; i < CHIP8_KEYS; i++) {
      keys[i] = IsKeyDown(keymap[i]) ? CHIP8_KEY_DOWN : CHIP8_KEY_UP;
    }
    chip8_send_keyboard(chip8, keys);

    if (!IsSoundPlaying(beep_sound) && chip8_is_beep(chip8)) { PlaySound(beep_sound); }

    if (chip8_should_tick(chip8)) {
      for (int i = 0; i < TICKS_PER_FRAME; i++) { chip8_tick(chip8); }

      if (chip8_is_framebuffer_dirty(chip8)) {
        UpdateTexture(framebuffer_texture, chip8_update_framebuffer(chip8));
      }
    }

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTextureEx(framebuffer_texture, (Vector2){0, 0}, 0.0f, SCALE, WHITE);
    EndDrawing();
  }

  UnloadTexture(framebuffer_texture);
  UnloadSound(beep_sound);
  CloseAudioDevice();
  CloseWindow();

  int exit_code = EXIT_SUCCESS;
  if (chip8_get_status(chip8) == CHIP8_STATE_FATAL) {
    fprintf(stderr, "Fatal error: %s\n", chip8_get_current_error_message(chip8));
    exit_code = EXIT_FAILURE;
  }
  chip8_destroy(chip8);
  return exit_code;
}
