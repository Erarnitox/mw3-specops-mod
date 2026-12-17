#----------------------------------------
# File:      CMakeLists.txt
# Author:    erarnitox - David Partsch
# Email:     david@erarnitox.de
# Website:   https://erarnitox.de
# Copyright: (c) 2026 David Partsch
# License:   MIT
# Date:      2026-12-17
# Revision:  6f8fec1
#----------------------------------------

cmake_minimum_required(VERSION 3.25)
project(mw3_specops_mod LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "Please use clang. It can compile for the PS3 without an SDK: cmake --preset default")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/Ps3.cmake)
include(cmake/Game.cmake)

# ---- Your copy of the game ------------------------------------------------------------------------------------------
set(GAME_ELF "${PROJECT_SOURCE_DIR}/work/default.elf" CACHE FILEPATH "The decrypted default.self of the game")
option(AT_YOUR_OWN_RISK "Go ahead with a version of the game that src/game/offsets.hpp doesn't describe" OFF)
check_game("${GAME_ELF}" "${PROJECT_SOURCE_DIR}/src/game/offsets.hpp")

# ---- The patcher: runs on your PC -----------------------------------------------------------------------------------
add_executable(patcher
  patcher/main.cpp
  patcher/elf_file.cpp
  patcher/free_space.cpp
  patcher/game_version.cpp
  patcher/patched_game.cpp
  patcher/signature.cpp
)

target_include_directories(patcher PRIVATE src)
target_compile_options(patcher PRIVATE -Wall -Wextra -Werror)

# ---- The mod: runs on the PS3 ---------------------------------------------------------------------------------------
add_executable(mod
  src/mod.cpp
  src/features/aimbot.cpp
  src/features/button_combo.cpp
  src/features/damage.cpp
  src/features/enemy_list.cpp
  src/features/enemy_overlay.cpp
  src/features/hud.cpp
  src/features/menu.cpp
  src/features/script_edits.cpp
  src/game/world.cpp
  src/hooks/hook.cpp
  src/hooks/hooks.cpp
  src/hooks/patches.cpp
  src/support/runtime.cpp
  src/ui/canvas.cpp
  src/ui/view.cpp
)

target_include_directories(mod PRIVATE src)
target_compile_options(mod PRIVATE -Wall -Wextra -Werror)
build_for_ps3(mod src/mod.ld)

# The linker has to know where the free space of the game is
set(MEMORY_LD "${PROJECT_BINARY_DIR}/memory.ld")
add_custom_command(
  OUTPUT "${MEMORY_LD}"
  COMMAND patcher space "${GAME_ELF}" "${MEMORY_LD}"
  DEPENDS patcher "${GAME_ELF}"
  VERBATIM)
add_custom_target(free_space DEPENDS "${MEMORY_LD}")
add_dependencies(mod free_space)
target_link_directories(mod PRIVATE "${PROJECT_BINARY_DIR}")
set_property(TARGET mod APPEND PROPERTY LINK_DEPENDS "${MEMORY_LD}")

# ---- The patched game -----------------------------------------------------------------------------------------------
set(PATCHED_ELF "${PROJECT_BINARY_DIR}/patched.elf")
add_custom_command(
  OUTPUT "${PATCHED_ELF}"
  COMMAND patcher patch "${GAME_ELF}" "$<TARGET_FILE:mod>" "${PATCHED_ELF}"
          "$<$<BOOL:${AT_YOUR_OWN_RISK}>:--at-your-own-risk>"
  DEPENDS patcher mod "${GAME_ELF}"
  COMMAND_EXPAND_LISTS
  VERBATIM)
add_custom_target(patched_game ALL DEPENDS "${PATCHED_ELF}")
