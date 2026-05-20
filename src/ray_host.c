#include <raylib.h>
#include <stdio.h>
#include "chip8/chip8.h"

#define SCALE 15
#define TICKS_IN_SECOND 10
#define FPS 60

bool write_framebuffer_dump(const framebuffer_t* fb) {
  FILE* f = fopen("./tests/dumps/fb_ibm_logo.dump", "wb");
  if (f != NULL) {
    fwrite(fb, sizeof(framebuffer_t), 1, f);
    fclose(f);
    return 0;
  } else {
    return 1;
  }
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "Rom path is not specified\n");
    return 0;
  }

  const int screen_width = FRAMEBUFFER_WIDTH * SCALE;
  const int screen_height = FRAMEBUFFER_HEIGHT * SCALE;
  InitWindow(screen_width, screen_height, "ray_host");
  SetTargetFPS(FPS);

  Image framebuffer_image = GenImageColor(FRAMEBUFFER_WIDTH, FRAMEBUFFER_HEIGHT, BLACK);
  Color *pixels = (Color *)framebuffer_image.data;

  Texture2D framebuffer_texture = LoadTextureFromImage(framebuffer_image);
  SetTextureFilter(framebuffer_texture, TEXTURE_FILTER_POINT);

  const framebuffer_t* framebuffer = {0};
  Chip8* chip8 = chip8_create();

  // chip8_load_rom(chip8, "./tests/roms/2-ibm-logo.ch8");
  chip8_load_rom(chip8, argv[1]);

  while (!WindowShouldClose()) {

    if (IsKeyPressed(KEY_F1)) {
      write_framebuffer_dump(framebuffer);
    }

    for (int i = 0; i < TICKS_IN_SECOND; i++) {
      chip8_tick(chip8);
    }

    if (chip8_is_framebuffer_dirty(chip8)) {
      framebuffer = chip8_update_framebuffer(chip8);

      ImageClearBackground(&framebuffer_image, BLACK);

      for (int y = 0; y < FRAMEBUFFER_HEIGHT; y++) {
        for (int x = 0; x < FRAMEBUFFER_WIDTH; x++) {
          if ((*framebuffer)[y][x]) {
            pixels[y * FRAMEBUFFER_WIDTH + x] = WHITE;
          }
        }
      }

      UpdateTexture(framebuffer_texture, framebuffer_image.data);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(framebuffer_texture, 
        (Rectangle){0, 0, FRAMEBUFFER_WIDTH, FRAMEBUFFER_HEIGHT},
        (Rectangle){0, 0, FRAMEBUFFER_WIDTH * SCALE, FRAMEBUFFER_HEIGHT * SCALE},
        (Vector2){0, 0}, 0.0f, WHITE);
    EndDrawing();
  }

  UnloadImage(framebuffer_image);
  UnloadTexture(framebuffer_texture);
  chip8_destroy(chip8);
  CloseWindow();

  return 0;
}
