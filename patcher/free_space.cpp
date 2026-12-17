//----------------------------------------
// File:      free_space.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "free_space.hpp"

#include <algorithm>
#include <format>
#include <fstream>
#include <stdexcept>

//----------------------------------------
// The next number that can be divided by `alignment`
//----------------------------------------
static constexpr std::uint64_t round_up(std::uint64_t value, std::uint64_t alignment) {
  return (value + alignment - 1) / alignment * alignment;
}

//----------------------------------------
// The first segment contains the code of the game, the second one its variables
//----------------------------------------
FreeSpace find_free_space(const ElfFile& game) {
  constexpr std::uint64_t page_size = 0x10000;
  const auto segments = game.segments();
  if (segments.size() < 2 || not segments[0].is_loaded() || not segments[1].is_loaded())
    throw std::runtime_error{"the game has unexpected segments"};

  const auto& code = segments[0];
  const auto& data = segments[1];
  const std::uint64_t end_of_variables = data.address + data.memory_size;
  const FreeSpace space{
    .code_start = round_up(code.address + code.file_size, 0x100),
    .code_end = code.address + data.offset - code.offset,
    .memory_start = round_up(end_of_variables, 0x10),
    .memory_end = round_up(end_of_variables, page_size),
  };
  if (space.code_start >= space.code_end || space.memory_start >= space.memory_end)
    throw std::runtime_error{"there is no free space in the game. Is it already patched?"};

  const auto unused = game.bytes(space.code_start - code.address + code.offset, space.code_end - space.code_start);
  if (not std::ranges::all_of(unused, [](std::uint8_t byte) { return byte == 0; }))
    throw std::runtime_error{"the space after the game's code is not empty. Is it already patched?"};
  return space;
}

//----------------------------------------
// The names "code" and "ram" are used in src/mod.ld
//----------------------------------------
void save_linker_script(const FreeSpace& space, const std::filesystem::path& path) {
  std::ofstream script{path};
  script << std::format(
    "/* Written by the patcher */\n"
    "MEMORY {{\n"
    "  code (rx) : ORIGIN = {:#x}, LENGTH = {:#x}\n"
    "  ram  (rw) : ORIGIN = {:#x}, LENGTH = {:#x}\n"
    "}}\n",
    space.code_start, space.code_end - space.code_start, space.memory_start, space.memory_end - space.memory_start);
  script.close();
  if (not script) throw std::runtime_error{"can't write " + path.string()};
}
