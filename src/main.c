#include "../include/chip8/memory.h"
#include <stdint.h>
#include <stdlib.h>


int main(int argc, char *argv[]) {
  Chip8 chip8 = {0};
  init_memory(&chip8);

  uint32_t expected_hash = (uint32_t)strtoul(argv[2], NULL, 16);
  load_rom(&chip8, argv[1]);

  if (verify_memory_crc32(&chip8, expected_hash)) {
      printf("CRC32 OK: %08X\n", expected_hash);
  } else {
      printf("CRC32 MISMATCH!\n");
      return 1;
  }

  return 0;
}
