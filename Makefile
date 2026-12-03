BUILD_DIR := build

.PHONY: all shared raylib ncurses love2d test demo clean help _reset

all: raylib

shared: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_SHARED=ON
	cmake --build $(BUILD_DIR)

raylib: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_HOST_RAYLIB=ON
	cmake --build $(BUILD_DIR)

ncurses: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_HOST_NCURSES=ON
	cmake --build $(BUILD_DIR)

love2d: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_HOST_LOVE2D=ON -DCHIP8_BUILD_SHARED=ON
	cmake --build $(BUILD_DIR)

test: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_TESTS=ON
	cmake --build $(BUILD_DIR)
	./$(BUILD_DIR)/all_tests

demo: _reset
	cmake -B $(BUILD_DIR) -DCHIP8_BUILD_DEMO=ON
	cmake --build $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

# Internal target: clears cached CHIP8_BUILD_* options from CMakeCache.txt
# so previous build flags don't bleed into the next target
_reset:
	@if [ -d "$(BUILD_DIR)" ]; then cmake -B $(BUILD_DIR) -U "CHIP8_BUILD_*" > /dev/null; fi

help:
	@echo "Available commands:"
	@echo "  make all      - build the default host (Raylib)"
	@echo "  make shared   - build the libchip8.so and chip8_ffi.h"
	@echo "  make raylib   - build the Raylib host"
	@echo "  make ncurses  - build the terminal host with ncurses"
	@echo "  make love2d   - build the Love2D host"
	@echo "  make test     - build and run unit tests"
	@echo "  make demo     - build the demo"
	@echo "  make clean    - remove the $(BUILD_DIR) directory"
