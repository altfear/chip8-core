#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <raylib.h>
#include "chip8/chip8.h"

#define SCALE 4
#define TICKS_PER_FRAME 10
#define FPS 60
#define CHIP8_NUM 8
#define ROW 4
#define COLUMN 2

int main(int argc, char *argv[]) {
  (void)(argc);
  (void)(argv);

  uint8_t *rom_buffers[CHIP8_NUM] = {0};
  Chip8 *instances[CHIP8_NUM]     = {0};
  Texture2D textures[CHIP8_NUM]   = {0};

  char *rom_paths[CHIP8_NUM] = {
    "./build/demo_roms/Airplane.ch8",
    "./build/demo_roms/Maze [David Winter, 199x].ch8",
    "./build/demo_roms/Framed MK2 [GV Samways, 1980].ch8",
    "./build/demo_roms/Brick (Brix hack, 1990).ch8",
    "./build/demo_roms/Tetris [Fran Dachille, 1991].ch8",
    "./build/demo_roms/Zero Demo [zeroZshadow, 2007].ch8",
    "./build/demo_roms/Trip8 Demo (2008) [Revival Studios].ch8",
    "./build/demo_roms/Space Invaders [David Winter].ch8",
  };

  Vector2 coords[CHIP8_NUM] = {
    (Vector2){0, 0},
    (Vector2){CHIP8_WIDTH * SCALE, 0},
    (Vector2){0, CHIP8_HEIGHT * SCALE},
    (Vector2){CHIP8_WIDTH * SCALE, CHIP8_HEIGHT * SCALE},
    (Vector2){0, CHIP8_HEIGHT * SCALE * 2},
    (Vector2){CHIP8_WIDTH * SCALE, CHIP8_HEIGHT * SCALE * 2},
    (Vector2){0, CHIP8_HEIGHT * SCALE * 3},
    (Vector2){CHIP8_WIDTH * SCALE, CHIP8_HEIGHT * SCALE * 3},
  };

  Color colors[CHIP8_NUM] = {
    RED,    GREEN,
    YELLOW, BLUE,
    VIOLET, BROWN,
    PINK,   ORANGE,
  };

  for (int i = 0; i < CHIP8_NUM; i++) {
    int bytes_read = 0;
    rom_buffers[i] = LoadFileData(rom_paths[i], &bytes_read);
    if (!rom_buffers[i]) { printf("Failed to load rom: %s\n", rom_paths[i]); return EXIT_FAILURE; }

    instances[i] = chip8_create();
    if (!instances[i]) { printf("Failed to create chip8"); return EXIT_FAILURE; }

    Chip8Error err = chip8_load_rom(instances[i], rom_buffers[i], (size_t)bytes_read);
    UnloadFileData(rom_buffers[i]);
    if (err) {
      fprintf(stderr, "%s\n", chip8_get_error_message(err));
      return EXIT_FAILURE;
    }
  }

  InitWindow(CHIP8_WIDTH * SCALE * CHIP8_NUM / ROW,
            CHIP8_HEIGHT * SCALE * CHIP8_NUM / COLUMN, "demo");
  SetTargetFPS(FPS);

  for (int i = 0; i < CHIP8_NUM; i++) {
    textures[i] = LoadTextureFromImage((Image){
    .width = CHIP8_WIDTH,
    .height = CHIP8_HEIGHT,
    .mipmaps = 1,
    .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});
    SetTextureFilter(textures[i], TEXTURE_FILTER_POINT);
  }

  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);
    for (int i = 0; i < CHIP8_NUM; i++) {
      chip8_timers_tick(instances[i]);
      for (int k = 0; k < TICKS_PER_FRAME; k++) { chip8_tick(instances[i]); }
      UpdateTexture(textures[i], chip8_update_framebuffer(instances[i]));
      DrawTextureEx(textures[i], coords[i], 0.0f, SCALE, colors[i]);
    }
    EndDrawing();
  }

  for (int i = 0; i < CHIP8_NUM; i++) { UnloadTexture(textures[i]); }
  for (int i = 0; i < CHIP8_NUM; i++) { chip8_destroy(instances[i]); }
  CloseWindow();
  return EXIT_SUCCESS;
}
