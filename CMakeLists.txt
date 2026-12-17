cmake_minimum_required(VERSION 3.25)
project(mw3_specops_mod LANGUAGES CXX ASM)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "Please use clang. It can compile for the PS3 without an SDK: cmake --preset default")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/Ps3.cmake)
include(CTest)

# ---- The mod: runs on the PS3 -------------------------------------------------------------------------------------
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
    src/game/functions.S
    src/game/world.cpp
    src/hooks/hooks.S
    src/hooks/hooks.cpp
    src/hooks/patches.cpp
    src/support/runtime.cpp
    src/ui/canvas.cpp
    src/ui/view.cpp
)
target_include_directories(mod PRIVATE src)
target_compile_options(mod PRIVATE -Wall -Wextra -Werror)
build_for_ps3(mod src/mod.ld)

# ---- The patcher: runs on your PC -----------------------------------------------------------------------------------
add_executable(patcher patcher/main.cpp patcher/elf_file.cpp patcher/patched_game.cpp)
target_compile_options(patcher PRIVATE -Wall -Wextra -Werror)

# ---- The patched game: needs your own copy of the game ----------------------------------------------------------------
set(GAME_ELF "${PROJECT_SOURCE_DIR}/work/default.elf" CACHE FILEPATH "Decrypted default.self of BLES01431 1.24")
set(GAME_SHA256 0904571c4da916ae2db0e085ebd329ddc6cdbd307aa90d2e0a79082740b16e43)
set(PATCHED_ELF "${PROJECT_BINARY_DIR}/patched.elf")
set(PATCHES_R2 "${PROJECT_BINARY_DIR}/full.r2")

if(EXISTS "${GAME_ELF}")
    file(SHA256 "${GAME_ELF}" found_sha256)
    if(NOT found_sha256 STREQUAL GAME_SHA256)
        message(FATAL_ERROR "${GAME_ELF} is not the clean default.elf of BLES01431 1.24")
    endif()
    add_custom_command(
        OUTPUT "${PATCHED_ELF}" "${PATCHES_R2}"
        COMMAND patcher "${GAME_ELF}" "$<TARGET_FILE:mod>" "${PATCHED_ELF}" "${PATCHES_R2}"
        DEPENDS patcher mod "${GAME_ELF}"
        VERBATIM)
    add_custom_target(patched_game ALL DEPENDS "${PATCHED_ELF}")
else()
    message(STATUS "${GAME_ELF} is missing: building only the mod, not the patched game")
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
