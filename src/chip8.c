#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "chip8/chip8.h"
#include "chip8/memory.h"
#include "chip8/cpu.h"
#include "chip8/types.h"



Chip8* chip8_init(int argc, char *argv[]) {
  Chip8 chip8 = {0};
  init_memory(&chip8.memory);
  init_cpu(&chip8.cpu);

  uint32_t expected_hash = (uint32_t)strtoul(argv[2], NULL, 16);
  load_rom(&chip8.memory, argv[1]);

  if (verify_memory_crc32(&chip8.memory, expected_hash)) {
      printf("CRC32 OK: %08X\n", expected_hash);
  } else {
      printf("CRC32 MISMATCH!\n");
      return false;
  }

  return true;
}
