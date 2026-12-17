//----------------------------------------
// File:      patched_game.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "patched_game.hpp"

#include "free_space.hpp"
#include "instructions.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

//----------------------------------------
// The section .patches is an array of Patch
//----------------------------------------
std::vector<PatchRequest> read_patches(const ElfFile& mod) {
  std::vector<PatchRequest> patches;
  for (auto rest = mod.section(".patches"); rest.size() >= sizeof(Patch); rest = rest.subspan(sizeof(Patch))) {
    const auto number = [&](std::size_t offset, std::size_t size) {
      return static_cast<std::uint32_t>(big_endian(rest.subspan(offset, size)));
    };
    const auto reason = rest.subspan(offsetof(Patch, reason), sizeof(Patch::reason));

    patches.push_back({number(offsetof(Patch, address), 4), PatchKind{number(offsetof(Patch, kind), 4)},
                       number(offsetof(Patch, value), 8), std::string{reason.begin(), std::ranges::find(reason, 0)}});
  }
  return patches;
}

//----------------------------------------
// The code segment grows up to the data in the file, the data segment up to the end of its last page
//----------------------------------------
void PatchedGame::make_room() {
  const FreeSpace space = find_free_space(file_);
  const auto segments = file_.segments();
  const auto code_size = to_big_endian(space.code_end - segments[0].address, 8);
  const auto data_size = to_big_endian(space.memory_end - segments[1].address, 8);

  file_.write(ElfFile::file_size_field(0), code_size);
  file_.write(ElfFile::memory_size_field(0), code_size);
  file_.write(ElfFile::memory_size_field(1), data_size);
}

//----------------------------------------
// The segment with our variables is not in the file
//----------------------------------------
void PatchedGame::add_code(const ElfFile& mod) {
  for (const auto& segment : mod.segments()) {
    if (not segment.is_loaded() || segment.file_size == 0) continue;
    const auto code = mod.bytes(segment.offset, segment.file_size);
    file_.write(file_.offset_of(segment.address, code.size()), code);
  }
}

//----------------------------------------
// The new instruction is made from the one that the game has now
//----------------------------------------
void PatchedGame::apply(const PatchRequest& patch) {
  const auto original = static_cast<std::uint32_t>(big_endian(file_.bytes(file_.offset_of(patch.address, 4), 4)));

  switch (patch.kind) {
  case PatchKind::hook: return add_hook(patch, original);
  case PatchKind::always_branch: return write(patch.address, ppc::always_branch(original));
  case PatchKind::number:
  case PatchKind::lower_address: return write(patch.address, ppc::with_number(original, patch.value));
  case PatchKind::upper_address: return write(patch.address, ppc::with_number(original, ppc::upper_half(patch.value)));
  }
  throw std::runtime_error{"unknown kind of patch"};
}

//----------------------------------------
// The gap for the original instruction is at the end of hook_entry() in src/hooks/hook.hpp
//----------------------------------------
void PatchedGame::add_hook(const PatchRequest& patch, std::uint32_t original) {
  const std::uint32_t gap = patch.value + original_instruction_offset;
  const auto instructions = ppc::moved(original, patch.address, gap);
  static_assert(sizeof(instructions) == original_instruction_size);

  for (std::uint32_t i = 0; i < instructions.size(); ++i) write(gap + 4 * i, instructions[i]);
  write(patch.address, ppc::branch(patch.address, patch.value));
}

//----------------------------------------
// Every instruction has 4 bytes
//----------------------------------------
void PatchedGame::write(std::uint32_t address, std::uint32_t instruction) {
  file_.write(file_.offset_of(address, 4), to_big_endian(instruction, 4));
}
