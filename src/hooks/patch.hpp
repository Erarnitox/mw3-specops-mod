//----------------------------------------
// File:      patch.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

//----------------------------------------
// What the patcher does with the instruction at an address
//----------------------------------------
enum class PatchKind : std::uint32_t {
  hook,          // replaces it by a jump to `code`, see hook.hpp
  always_branch, // turns a conditional branch into one that is always taken
  number,        // replaces the number in its lower half, such as 0x20 in "cmpwi r3, 0x20"
  upper_address, // replaces the upper half of an address by the one of `variable`
  lower_address, // replaces the lower half of an address by the one of `variable`
};

//----------------------------------------
// The new value. Which member is used depends on the kind.
//----------------------------------------
union PatchValue {
  std::uint64_t number;
  const void* variable;
  void (*code)();
};

//----------------------------------------
// One change to the game. The compiled mod contains a list of them in the section .patches, and the patcher
// reads that list.
//----------------------------------------
struct Patch {
  std::uint32_t address;
  PatchKind kind;
  PatchValue value;
  std::array<char, 48> reason;
};
static_assert(sizeof(Patch) == 64, "the PC and the PS3 have to agree on the layout");

//----------------------------------------
// The gap for the original instruction: where it starts in hook_entry(), and how many bytes it has
//----------------------------------------
inline constexpr std::size_t original_instruction_offset = 60;
inline constexpr std::size_t original_instruction_size = 16;

//----------------------------------------
// A reason that is too long stops the build
//----------------------------------------
consteval std::array<char, 48> patch_reason(const char* text) {
  std::array<char, 48> reason{};
  for (std::size_t i = 0; text[i]; ++i) reason[i] = text[i];
  return reason;
}
