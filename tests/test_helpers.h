#ifndef TEST_HELPERS
#define TEST_HELPERS

#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "chip8/types.h"

#define ASSERT_NO_CRASH(statement) do { \
  pid_t pid = fork(); \
  if (pid == 0) { \
    statement; \
    _exit(0); \
  } \
  int status; \
  waitpid(pid, &status, 0); \
  if (WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV) { \
    TEST_FAIL_MESSAGE("Critical error: " #statement " caused Segmentation Fault!"); \
  } \
} while(0)

#endif


extern Chip8 chip8;
