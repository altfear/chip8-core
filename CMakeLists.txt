cmake_minimum_required(VERSION 3.14)
project(Chip8 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CHIP8_COMPILE_FLAGS -Wall -Wextra -Wpedantic)

option(CHIP8_BUILD_TESTS "Build unit tests with Unity" OFF)
option(CHIP8_BUILD_SHARED "Build shared object" OFF)
option(CHIP8_BUILD_HOST_RAYLIB "Build raylib host" OFF)
option(CHIP8_BUILD_HOST_NCURSES "Build ncurses host" OFF)
option(CHIP8_BUILD_HOST_LOVE2D "Build love2d host" OFF)

set(CHIP8_SOURCES
  src/memory.c
  src/cpu.c
  src/chip8.c
  src/error.c
)

add_library(chip8_lib STATIC ${CHIP8_SOURCES})
target_include_directories(chip8_lib PUBLIC include)
target_compile_options(chip8_lib PRIVATE ${CHIP8_COMPILE_FLAGS})

if(CHIP8_BUILD_SHARED)
  file(READ "${CMAKE_SOURCE_DIR}/include/chip8/chip8.h" FFI_CONTENT)
  string(REGEX REPLACE "(^|\n)[ \t]*#[^\n]*" "" FFI_CONTENT "${FFI_CONTENT}")
  string(REPLACE "CHIP8_EXPORT " "" FFI_CONTENT "${FFI_CONTENT}")
  string(REPLACE "CHIP8_EXPORT" "" FFI_CONTENT "${FFI_CONTENT}")
  string(REGEX REPLACE "^\n+" "" FFI_CONTENT "${FFI_CONTENT}")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/chip8_ffi.h" "${FFI_CONTENT}")

  add_library(chip8_shared SHARED ${CHIP8_SOURCES})
  target_include_directories(chip8_shared PUBLIC include)
  target_compile_options(chip8_shared PRIVATE ${CHIP8_COMPILE_FLAGS} -fvisibility=hidden)
  set_target_properties(chip8_shared PROPERTIES OUTPUT_NAME "chip8")
endif()

if(CHIP8_BUILD_HOST_LOVE2D)
  set(LOVE2D_ZIP "${CMAKE_CURRENT_BINARY_DIR}/love2d_host.love")

  add_custom_target(chip8_love2d ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_SOURCE_DIR}/examples/love2d/main.lua"
      "${CMAKE_CURRENT_BINARY_DIR}/main.lua"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_SOURCE_DIR}/assets/beep.wav"
      "${CMAKE_CURRENT_BINARY_DIR}/assets/beep.wav"

    COMMAND ${CMAKE_COMMAND} -E tar "cfv" "${LOVE2D_ZIP}" --format=zip
      "$<TARGET_FILE:chip8_shared>"
      "chip8_ffi.h"
      "main.lua"
      "assets/beep.wav"

    COMMAND ${CMAKE_COMMAND} -E rm -f
      "$<TARGET_FILE:chip8_shared>"
      "chip8_ffi.h"
      "main.lua"
      "assets/beep.wav"

    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    DEPENDS chip8_shared
      "${CMAKE_CURRENT_BINARY_DIR/chip8_ffi.h}"
      "${CMAKE_SOURCE_DIR/examples/love2d/main.lua}"
      "${CMAKE_SOURCE_DIR/assets/beep.wav}"
    VERBATIM
  )
endif()

if(CHIP8_BUILD_HOST_RAYLIB)
  find_package(raylib REQUIRED)
  add_executable(chip8_raylib examples/raylib/ray_host.c)
  target_link_libraries(chip8_raylib PRIVATE chip8_lib raylib)
  target_compile_options(chip8_raylib PRIVATE ${CHIP8_COMPILE_FLAGS})
endif()

if(CHIP8_BUILD_HOST_NCURSES)
  find_package(Curses REQUIRED)
  add_executable(chip8_ncurses examples/ncurses/ncurses_host.c)
  target_include_directories(chip8_ncurses PRIVATE ${CURSES_INCLUDE_DIRS})
  target_link_libraries(chip8_ncurses PRIVATE chip8_lib ${CURSES_LIBRARIES})
  target_compile_options(chip8_ncurses PRIVATE ${CHIP8_COMPILE_FLAGS})
endif()

if(CHIP8_BUILD_TESTS)
  include(FetchContent)
  FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/throwtheswitch/unity
    GIT_TAG v2.6.0
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(unity)

  target_compile_definitions(unity PUBLIC UNITY_OUTPUT_COLOR)

  enable_testing()

  add_executable(all_tests
    tests/test_main.c
    tests/test_opcodes.c
    tests/test_api_public.c
    tests/test_api_internal.c
    tests/test_integration.c
  )

  target_include_directories(all_tests PRIVATE tests)
  target_link_libraries(all_tests PRIVATE chip8_lib unity)
  target_compile_options(all_tests PRIVATE ${CHIP8_COMPILE_FLAGS})

  add_test(NAME chip8_unit_tests COMMAND all_tests WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

  add_custom_target(run_tests
    COMMAND all_tests || cmake -E true
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
  )
endif()
