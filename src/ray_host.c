#include <raylib.h>
#include <stdio.h>
#include "chip8/chip8.h"

#define SCALE 15
#define TICKS_PER_FRAME 10
#define FPS 60

int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "Rom path is not specified\n");
    return 1;
  }

  Chip8* chip8 = chip8_create();

  if (!chip8_load_rom(chip8, argv[1])) {
    chip8_destroy(chip8);
    return 1;
  }

  InitWindow(FRAMEBUFFER_WIDTH * SCALE, FRAMEBUFFER_HEIGHT * SCALE, "ray_host");
  SetTargetFPS(FPS);

  Texture2D framebuffer_texture = LoadTextureFromImage((Image){
    .width = FRAMEBUFFER_WIDTH,
    .height = FRAMEBUFFER_HEIGHT,
    .mipmaps = 1,
    .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});

  SetTextureFilter(framebuffer_texture, TEXTURE_FILTER_POINT);

  static const KeyboardKey chip8_keymap[16] = {
    KEY_X, KEY_ONE, KEY_TWO, KEY_THREE, KEY_Q, KEY_W, KEY_E, KEY_A,
    KEY_S, KEY_D, KEY_Z, KEY_C, KEY_FOUR, KEY_R, KEY_F, KEY_V};
  uint8_t keys[16] = {0};

  InitAudioDevice();
  Sound beep_sound = LoadSound("assets/beep.wav");

  while (!WindowShouldClose() && !chip8_should_terminate(chip8)) {
    chip8_timers_tick(chip8);

    for (int i = 0; i < 16; i++) keys[i] = IsKeyDown(chip8_keymap[i]) ? 1 : 0;
    chip8_send_keyboard(chip8, keys);

    if (!IsSoundPlaying(beep_sound) && chip8_is_beep(chip8)) PlaySound(beep_sound);

    if (chip8_should_tick(chip8)) {
      for (int i = 0; i < TICKS_PER_FRAME; i++) chip8_tick(chip8);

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
  CloseWindow();

  int exit_code = 0;
  if (chip8_get_status(chip8) == FATAL_ERROR) {
    fprintf(stderr, "Fatal error: %s\n", chip8_get_current_error_message(chip8));
    exit_code = 1;
  }
  chip8_destroy(chip8);
  return exit_code;
}
