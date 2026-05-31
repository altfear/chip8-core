cmake_minimum_required(VERSION 3.10)
project(Chip8 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ZLIB REQUIRED)
find_package(raylib REQUIRED)

find_path(UNITY_INCLUDE_DIR NAMES unity.h PATH_SUFFIXES unity)
find_library(UNITY_LIBRARY NAMES unity)

add_library(chip8_lib STATIC 
    src/memory.c
    src/cpu.c
    src/chip8.c
    src/error.c
)
target_include_directories(chip8_lib PUBLIC include)
target_link_libraries(chip8_lib PRIVATE ZLIB::ZLIB)

add_executable(chip8 src/ray_host.c)
target_link_libraries(chip8 PRIVATE chip8_lib)
target_link_libraries(chip8 PRIVATE raylib)

enable_testing()
add_executable(unit_tests tests/cpu_test.c)

target_include_directories(unit_tests PRIVATE ${UNITY_INCLUDE_DIR})
target_link_libraries(unit_tests PRIVATE ${UNITY_LIBRARY} chip8_lib)

add_test(NAME AllTests COMMAND unit_tests)
