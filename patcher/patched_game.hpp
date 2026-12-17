//----------------------------------------
// File:      patched_game.hpp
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

#include "hooks/patch.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

//----------------------------------------
// One change that the mod wants, see Patch in src/hooks/patch.hpp
//----------------------------------------
struct PatchRequest {
  std::uint32_t address;
  PatchKind kind;
  std::uint32_t value; // a number or an address, depending on the kind
  std::string reason;
};

//----------------------------------------
// Reads the list of changes from the compiled mod
//----------------------------------------
std::vector<PatchRequest> read_patches(const ElfFile& mod);

//----------------------------------------
// The game while the mod is put into it
//----------------------------------------
class PatchedGame {
public:
  //----------------------------------------
  // Starts with a copy of the original game
  //----------------------------------------
  explicit PatchedGame(ElfFile original) : file_{std::move(original)} {
  }

  //----------------------------------------
  // Makes both segments larger, so that the game loads our code and has memory for our variables
  //----------------------------------------
  void make_room();

  //----------------------------------------
  // Copies the compiled mod into the free space
  //----------------------------------------
  void add_code(const ElfFile& mod);

  //----------------------------------------
  // Changes one instruction of the game
  //----------------------------------------
  void apply(const PatchRequest& patch);

  //----------------------------------------
  // Writes the patched game
  //----------------------------------------
  void save(const std::filesystem::path& path) const {
    file_.save(path);
  }

private:
  //----------------------------------------
  // Replaces an instruction by a jump to our code, and moves the original one there
  //----------------------------------------
  void add_hook(const PatchRequest& patch, std::uint32_t original);

  //----------------------------------------
  // Writes one instruction
  //----------------------------------------
  void write(std::uint32_t address, std::uint32_t instruction);

  ElfFile file_;
};
