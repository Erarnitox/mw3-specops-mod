//----------------------------------------
// File:      free_space.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "elf_file.hpp"

#include <cstdint>
#include <filesystem>

//----------------------------------------
// Space that the game doesn't use. Segments start on 64 KB pages, so there is a rest after each of them.
//----------------------------------------
struct FreeSpace {
  std::uint64_t code_start; // zeros in the file, after the game's code
  std::uint64_t code_end;
  std::uint64_t memory_start; // after the game's variables
  std::uint64_t memory_end;
};

//----------------------------------------
// Throws if the game is already patched
//----------------------------------------
FreeSpace find_free_space(const ElfFile& game);

//----------------------------------------
// Tells the linker about the space, see src/mod.ld
//----------------------------------------
void save_linker_script(const FreeSpace& space, const std::filesystem::path& path);
