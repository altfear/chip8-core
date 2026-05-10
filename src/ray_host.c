#include <raylib.h>
#include "chip8/chip8.h"

int main(int argc, char *argv[]) {

  chip8_init(argc, argv);

  const int screenWidth = 800;
  const int screenHeight = 450;

  InitWindow(screenWidth, screenHeight, "ray_host");

  SetTargetFPS(60);

  while (!WindowShouldClose()) {
 
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawText("Text", 190, 200, 20, LIGHTGRAY);
    EndDrawing();
  }
  
  CloseWindow();

  return 0;
}
