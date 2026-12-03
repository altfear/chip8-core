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
option(CHIP8_BUILD_DEMO "Build demo" OFF)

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

if(CHIP8_BUILD_DEMO)
  find_package(raylib REQUIRED)
  add_executable(chip8_demo examples/raylib/demo.c)
  target_link_libraries(chip8_demo PRIVATE chip8_lib raylib)
  target_compile_options(chip8_demo PRIVATE ${CHIP8_COMPILE_FLAGS})

  set(ROM_BASE_URL "https://raw.githubusercontent.com/kripod/chip8-roms/master")
  set(ROM_DEST_DIR "$<TARGET_FILE_DIR:chip8_demo>/demo_roms")

  set(DEMO_ROMS
    "games/Airplane.ch8|Airplane.ch8|685eb8058d7d1a0f72ec73b78bab2254e80ca61973ee2912ab89d26b7a3f4ed1"
    "games/Brick%20(Brix%20hack,%201990).ch8|Brick (Brix hack, 1990).ch8|6cff0eba199d953ef05c03efd5871c42762a7ad97db9fb000e75279554087f91"
    "programs/Framed%20MK2%20%5BGV%20Samways,%201980%5D.ch8|Framed MK2 [GV Samways, 1980].ch8|ccbad2ddb2826862a706c3ec4c6460540ec68cebe7d5d7a7bd566c20a6437400"
    "demos/Maze%20%5BDavid%20Winter,%20199x%5D.ch8|Maze [David Winter, 199x].ch8|86437986e84b5c944f8883547b4380cbdaacb08503bf1cb65f7167782f786060"
    "games/Space%20Invaders%20%5BDavid%20Winter%5D.ch8|Space Invaders [David Winter].ch8|00bb7001de52b562d98357d33375406c6d0308466d7d95c2580537d2451a75cd"
    "games/Tetris%20%5BFran%20Dachille,%201991%5D.ch8|Tetris [Fran Dachille, 1991].ch8|667cb026dee03f59f3a2fd81a2ffeab47da87731883f9601d37ba019976f94dd"
    "demos/Trip8%20Demo%20(2008)%20%5BRevival%20Studios%5D.ch8|Trip8 Demo (2008) [Revival Studios].ch8|f0361a79c123798ef5dfacb38ce8e78949e6625bcdab59ab8974b13ab9ea2775"
    "demos/Zero%20Demo%20%5BzeroZshadow,%202007%5D.ch8|Zero Demo [zeroZshadow, 2007].ch8|f6c15905b8084b6af5ce4908ba8f12c90dcb62301d1845bc26c31f59114e285f"
  )

  set(DOWNLOAD_COMMANDS "")
  foreach(ROM_ENTRY IN LISTS DEMO_ROMS)
    string(REPLACE "|" ";" ROM_PAIR "${ROM_ENTRY}")
    list(GET ROM_PAIR 0 REMOTE_PATH)
    list(GET ROM_PAIR 1 LOCAL_NAME)
    list(GET ROM_PAIR 2 EXPECTED_SHA256)

    list(APPEND DOWNLOAD_COMMANDS
      COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/download_rom.cmake"
        "${ROM_BASE_URL}/${REMOTE_PATH}"
        "${ROM_DEST_DIR}/${LOCAL_NAME}"
        "${EXPECTED_SHA256}"
    )
  endforeach()

  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/download_rom.cmake" "
    set(URL \"\${CMAKE_ARGV3}\")
    set(DEST \"\${CMAKE_ARGV4}\")
    set(EXPECTED_HASH \"\${CMAKE_ARGV5}\")
    set(NEED_DOWNLOAD TRUE)

    if(EXISTS \"\${DEST}\")
      file(SHA256 \"\${DEST}\" ACTUAL_HASH)
      if(ACTUAL_HASH STREQUAL EXPECTED_HASH)
        set(NEED_DOWNLOAD FALSE)
      else()
        message(STATUS \"Hash mismatch for \${DEST}, re-downloading...\")
        file(REMOVE \"\${DEST}\")
      endif()
    endif()

    if(NEED_DOWNLOAD)
      message(STATUS \"Downloading \${DEST}...\")
      file(DOWNLOAD \"\${URL}\" \"\${DEST}\"
        EXPECTED_HASH SHA256=\${EXPECTED_HASH}
        STATUS st
      )
      list(GET st 0 code)
      list(GET st 1 err_msg)
      if(NOT code EQUAL 0)
        file(REMOVE \"\${DEST}\")
        message(FATAL_ERROR \"Failed to download \${URL}: \${err_msg}\")
      endif()
    endif()
  ")

  add_custom_command(TARGET chip8_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${ROM_DEST_DIR}"
    ${DOWNLOAD_COMMANDS}
    COMMENT "Fetching and verifying demo ROMs for chip8_demo"
    VERBATIM
  )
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
    GIT_TAG 860062d51b2e8a75d150337b63ca2a472840d13c #v2.6.0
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
