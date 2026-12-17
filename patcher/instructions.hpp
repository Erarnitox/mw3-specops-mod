//----------------------------------------
// File:      instructions.hpp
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
#include <cstdint>
#include <stdexcept>

//----------------------------------------
// The few PowerPC instructions that the patcher has to understand
//----------------------------------------
namespace ppc {
  //----------------------------------------
  // Both have 32 bits
  //----------------------------------------
  using Address = std::uint32_t;
  using Instruction = std::uint32_t;
  inline constexpr Instruction nop = 0x60000000;

  //----------------------------------------
  // A number with `bits` bits that can be negative
  //----------------------------------------
  constexpr std::int32_t sign_extend(std::uint32_t value, int bits) {
    const int unused = 32 - bits;
    return static_cast<std::int32_t>(value << unused) >> unused;
  }

  //----------------------------------------
  // "b" or, with link, "bl". It contains the distance to the target and reaches 32 MB in both directions.
  //----------------------------------------
  constexpr Instruction branch(Address from, Address to, bool link = false) {
    const auto distance = static_cast<std::int32_t>(to - from);
    if (distance % 4 != 0 || sign_extend(static_cast<std::uint32_t>(distance), 26) != distance)
      throw std::out_of_range{"branch target is out of reach"};
    return 0x48000000U | (static_cast<std::uint32_t>(distance) & 0x03FFFFFCU) | (link ? 1U : 0U);
  }

  //----------------------------------------
  // Turns a conditional branch such as "beq" into "b" with the same target
  //----------------------------------------
  constexpr Instruction always_branch(Instruction instruction) {
    if (instruction >> 26 != 16 || (instruction & 3) != 0)
      throw std::invalid_argument{"this is not a conditional branch"};
    return branch(0, static_cast<std::uint32_t>(sign_extend(instruction & 0xFFFCU, 16)));
  }

  //----------------------------------------
  // Replaces the number in the lower half of an instruction
  //----------------------------------------
  constexpr Instruction with_number(Instruction instruction, std::uint32_t number) {
    return (instruction & 0xFFFF0000U) | (number & 0xFFFFU);
  }

  //----------------------------------------
  // The upper half of an address, as "lis" needs it. The lower half is added as a number that can be negative, and
  // then the upper half has to be one higher.
  //----------------------------------------
  constexpr std::uint32_t upper_half(Address address) {
    return (address + 0x8000U) >> 16;
  }

  //----------------------------------------
  // The address that two such halves belong to
  //----------------------------------------
  constexpr Address join_halves(std::uint32_t upper, std::uint32_t lower) {
    return (upper << 16) + static_cast<std::uint32_t>(sign_extend(lower, 16));
  }

  //----------------------------------------
  // The instruction from `site` for another place, `slot`, together with the way back to the game. Branches need a
  // new distance. A conditional branch doesn't reach far enough, so it jumps to a normal one.
  //----------------------------------------
  constexpr std::array<Instruction, 4> moved(Instruction instruction, Address site, Address slot) {
    const std::uint32_t opcode = instruction >> 26;
    const bool absolute = instruction & 2;
    const bool link = instruction & 1;
    const Address next = site + 4;

    if (opcode == 18 && not absolute) { // b, bl
      const Address target = site + static_cast<std::uint32_t>(sign_extend(instruction & 0x03FFFFFCU, 26));
      return {branch(slot, target, link), branch(slot + 4, next), nop, nop};
    }

    if (opcode == 16 && not absolute) { // bc
      if (link) throw std::invalid_argument{"a hook can't replace a conditional call"};
      const Address target = site + static_cast<std::uint32_t>(sign_extend(instruction & 0xFFFCU, 16));
      return {(instruction & 0xFFFF0000U) | 8U, branch(slot + 4, next), branch(slot + 8, target), nop};
    }
    return {instruction, branch(slot + 4, next), nop, nop};
  }
} // namespace ppc
