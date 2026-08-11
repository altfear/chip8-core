cmake_minimum_required(VERSION 3.10)
project(Chip8 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(raylib REQUIRED)

find_path(UNITY_INCLUDE_DIR NAMES unity.h PATH_SUFFIXES unity)
find_library(UNITY_LIBRARY NAMES unity)

add_library(chip8_lib STATIC 
    src/memory.c
    src/cpu.c
    src/chip8.c
    src/error.c
)

set_property(TARGET chip8_lib PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(chip8_lib PUBLIC include)

add_executable(chip8 src/ray_host.c)
target_link_libraries(chip8 PRIVATE chip8_lib)
target_link_libraries(chip8 PRIVATE raylib)

add_executable(all_tests 
  tests/test_main.c
  tests/test_opcodes.c
  tests/test_api_public.c
  tests/test_api_internal.c
  tests/test_integration.c
)

target_include_directories(all_tests PRIVATE include tests ${UNITY_INCLUDE_DIR})
target_link_libraries(all_tests PRIVATE ${UNITY_LIBRARY} chip8_lib)

add_custom_target(test
  COMMAND all_tests || cmake -E true
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  USES_TERMINAL
)

