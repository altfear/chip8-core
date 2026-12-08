# chip8-core
This project is a minimalist CHIP-8 emulator core written in plain C that handles opcode execution while leaving graphics, audio, and timing to the host application.

## Contents
- [Demo](#demo)
- [Features](#features)
- [Build](#build)
- [Example](#example)
- [API](#api)
- [Framebuffer](#framebuffer)
- [Keyboard](#keyboard)
- [States](#states)
- [Quirks](#quirks)
- [FFI](#ffi)
- [Tests](#tests)
- [Credits](#credits)
- [License](#license)

## Demo
https://github.com/user-attachments/assets/bf8dbea5-ef51-4962-96c4-ccbdc644e2dd

ROMs shown in the demo, from [kripod/chip8-roms](https://github.com/kripod/chip8-roms):
- `Airplane.ch8`
- `Maze [David Winter, 199x].ch8`
- `Framed MK2 [GV Samways, 1980].ch8`
- `Brick (Brix hack, 1990).ch8`
- `Tetris [Fran Dachille, 1991].ch8`
- `Zero Demo [zeroZshadow, 2007].ch8`
- `Trip8 Demo (2008) [Revival Studios].ch8`
- `Space Invaders [David Winter].ch8`

## Features
- **No dependencies** — plain C, no I/O, no backend linked in.
- **No global state** — instances are independent; the demo runs eight ROMs in a single process.
- **No internal loop, clock or blocking** — the host sets the opcode rate, ticks the timers and polls the wait states.
- **5 quirks, 2 presets** — selected by prepared bitmasks.
- **Callable from other languages via FFI** — shared library plus a generated FFI header.
- **Thorough testing** — covers individual opcodes and Timendus' test suite, using a seedable random number generator for repeatable results.

## Build
The project uses CMake, with a Make wrapper:

| Command | Result | Requires |
| --- | --- | --- |
| `make raylib && ./build/chip8_raylib <rom.ch8>` | Run Raylib host (graphical, native) | raylib |
| `make ncurses && ./build/chip8_ncurses <rom.ch8>` | Run ncurses host (terminal, native) | ncurses |
| `make love2d && love ./build/chip8.love <rom.ch8>` | Run LÖVE2D host (graphical, via FFI) | lua, love2d |
| `make shared` | Build `libchip8.so` + `chip8_ffi.h` | — |
| `make test` | Run unit tests | network (fetches Unity) |
| `make demo && ./build/chip8_demo` | Run the demo | raylib, network (fetches ROMs) |
| `make clean` | Remove the build directory | — |

## Example
```c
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
```

## API
### Lifecycle

| Function | Description |
| --- | --- |
| `Chip8 *chip8_create(void)` | Allocate and initialize an instance in `CHIP8_STATE_RUNNING`. |
| `Chip8 *chip8_init(Chip8 *chip8)` | Reset an existing instance to its initial state without reallocating. |
| `void chip8_destroy(Chip8 *chip8)` | Free the instance. |
| `Chip8Error chip8_load_rom(Chip8 *chip8, const uint8_t *rom_ptr, size_t rom_size)` | Load a ROM. On error the instance is left untouched, so it can be reused immediately. |

### Execution

| Function | Description |
| --- | --- |
| `void chip8_tick(Chip8 *chip8)` | Execute one opcode. |
| `void chip8_timers_tick(Chip8 *chip8)` | Advance timers and clear the VBLANK wait. Must be called 60 times per second. |
| `bool chip8_should_tick(const Chip8 *chip8)` | Whether an opcode may be executed now; false while the VBLANK wait is pending. |
| `bool chip8_should_terminate(const Chip8 *chip8)` | Whether the instance is unable to keep running. |
| `Chip8State chip8_get_status(const Chip8 *chip8)` | Get current state, see [States](#states). |
| `void chip8_set_quirks(Chip8 *chip8, uint8_t mask)` | Set quirks by mask. see [Quirks](#quirks). |
| `bool chip8_set_seed(Chip8 *chip8, uint32_t seed)` | Seed the PRNG. Default is 0xDEADBEEF. |

### Video, input, sound

| Function | Description |
| --- | --- |
| `bool chip8_is_framebuffer_dirty(const Chip8 *chip8)` | Whether the framebuffer changed since the last update — avoids redundant redraws. |
| `chip8_framebuffer_t *chip8_update_framebuffer(Chip8 *chip8)` | Refresh the framebuffer and return a pointer to it. |
| `void chip8_send_keyboard(Chip8 *chip8, uint8_t keyboard[CHIP8_KEYS])` | Feed the current key states into the instance. see [Keyboard](#keyboard) |
| `bool chip8_is_beep(const Chip8 *chip8)` | Whether the instance should be beeping. |

### Errors and utilities

| Function | Description |
| --- | --- |
| `Chip8Error chip8_get_error_code(const Chip8 *chip8)` | Error code stored in the instance. |
| `const char *chip8_get_error_message(Chip8Error error_code)` | Message for a given error code. |
| `const char *chip8_get_current_error_message(const Chip8 *chip8)` | Message for the instance's current error. |
| `uint32_t chip8_crc32(const uint8_t *data, size_t data_size)` | Compute CRC-32/zlib. |

### Framebuffer
A 32×64 matrix of bytes, one per pixel: `CHIP8_PIXEL_OFF (0)`, `CHIP8_PIXEL_ON (255)`.
```c
typedef uint8_t chip8_framebuffer_t[CHIP8_HEIGHT][CHIP8_WIDTH];
```

### Keyboard
The host passes an array of `CHIP8_KEYS (16)` bytes, one per key: `CHIP8_KEY_DOWN (1)` — pressed, `CHIP8_KEY_UP (0)` — released.
Index order: `x 1 2 3 q w e a s d z c 4 r f v`. Which maps the CHIP-8 keypad onto the left half of a QWERTY keyboard:
```
CHIP-8   ->  QWERTY
1 2 3 C  ->  1 2 3 4
4 5 6 D  ->  Q W E R
7 8 9 E  ->  A S D F
A 0 B F  ->  Z X C V
```

### States

| State | Value | Meaning |
| --- | --- | --- |
| `CHIP8_STATE_NOT_FOUND` | `-1` | Virtual state, reported for a `NULL` instance pointer. |
| `CHIP8_STATE_RUNNING` | `0` | Running normally. |
| `CHIP8_STATE_WAITING_INPUT` | `1` | Waiting for key press (blocked on FX0A). |
| `CHIP8_STATE_WAITING_NEXT_FRAME` | `2` | Waiting for the next frame before continuing. |
| `CHIP8_STATE_FATAL` | `3` | Broken, cannot continue. |

### Quirks

| Quirk | Mask | Behaviour |
| --- | --- | --- |
| `CHIP8_QUIRK_VF_RESET` | `0x01` | AND, OR and XOR (`8XY1`, `8XY2`, `8XY3`) reset the flag register `VF` to zero. |
| `CHIP8_QUIRK_MEMORY` | `0x02` | Save and load (`FX55`, `FX65`) increment the index register. |
| `CHIP8_QUIRK_DISPLAY_WAIT` | `0x04` | Drawing sprites waits for the vertical blank interrupt. |
| `CHIP8_QUIRK_SHIFTING` | `0x08` | Shifts (`8XY6`, `8XYE`) operate on `VX` in place instead of storing the shifted `VY` into `VX`. |
| `CHIP8_QUIRK_JUMPING` | `0x10` | Jump with offset (`BNNN`) uses `VX` instead of `V0`, where `X` is the highest nibble of `NNN`. |

**Presets**:

| Preset | Mask | Combination |
| --- | --- | --- |
| `CHIP8_PRESET_CLASSIC` | `0x07` | `VF_RESET \| MEMORY \| DISPLAY_WAIT` — **default** |
| `CHIP8_PRESET_MODERN` | `0x18` | `SHIFTING \| JUMPING` |

### FFI
`make shared` produces `libchip8.so` and generates `chip8_ffi.h`, a header intended for FFI parsers in other languages:

| Language | Binding |
| --- | --- |
| Lua | `ffi.cdef` |
| Python | `cffi` |
| PHP | `FFI::cdef` |
| Zig | `@cImport` |
| Ruby | `ffi-parser` |

> [!NOTE]
> Only Lua (`ffi.cdef`) is verified in practice — it powers the [LÖVE2D host](#build). Other parsers may need small adjustments to `chip8_ffi.h`.

## Tests
Four layers, run with `make test`:

| File | Scope |
| --- | --- |
| `test_api_internal.c` | Internal API |
| `test_api_public.c` | Public API |
| `test_integration.c` | Integration runs against test ROMs |
| `test_opcodes.c` | Individual opcodes |

The test ROMs in `tests/roms/` come from [Timendus/chip8-test-suite](https://github.com/Timendus/chip8-test-suite) and are licensed under GPL-3.0. See [Credits](#credits).

## Credits
- **Demo ROMs** — [kripod/chip8-roms](https://github.com/kripod/chip8-roms), by their respective authors.
- **Test ROMs** — [Timendus/chip8-test-suite](https://github.com/Timendus/chip8-test-suite). These ROM files and their upstream source code are licensed under the GNU General Public License v3.0; full text in `tests/roms/LICENSE`.

## License
This project is licensed under the zlib License — see the [LICENSE](LICENSE) file for details.

Third-party assets keep their own licenses — see [Credits](#credits).
