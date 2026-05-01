cmake_minimum_required(VERSION 3.10)

project(Chip8 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(ZLIB REQUIRED)

add_executable(chip8 src/main.c src/memory.c)

target_include_directories(chip8 PRIVATE include)

target_link_libraries(chip8 PRIVATE ZLIB::ZLIB)
