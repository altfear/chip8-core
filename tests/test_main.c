#include "test_helpers.h"
#include <unity.h>

Chip8 chip8;

void test_opcodes_run(void);
void test_api_public_run(void);
void test_api_internal_run(void);
void test_integration_run(void);

void setUp(void) {
  chip8_init(&chip8);
}

void tearDown(void) {}

int main(void) {
  UNITY_BEGIN();

  Unity.TestFile = "test_opcodes.c";
  test_opcodes_run();

  UNITY_PRINT_EOL();
  Unity.TestFile = "test_api_public.c";
  test_api_public_run();

  UNITY_PRINT_EOL();
  Unity.TestFile = "test_api_internal.c";
  test_api_internal_run();

  UNITY_PRINT_EOL();
  Unity.TestFile = "test_integration.c";
  test_integration_run();

  return UNITY_END();
}
