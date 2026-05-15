#ifndef CHIP8_H
#define CHIP8_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef struct Chip8 Chip8;

Chip8* chip8_create(void);

Chip8* chip8_init(Chip8 *chip8);

void chip8_tick(Chip8 *chip8);

const uint64_t* chip8_get_display(Chip8 *chip8);

void chip8_destroy(Chip8 *chip8);

void chip8_timers_tick(Chip8 *chip8);

bool chip8_is_beep(Chip8 *chip8);

void chip8_send_keyboard(Chip8 *chip8, uint16_t keyboard);

size_t chip8_get_size(Chip8 *chip8);

int chip8_get_status(Chip8 *chip8);

int chip8_get_error_code(Chip8 *chip8);

#endif
