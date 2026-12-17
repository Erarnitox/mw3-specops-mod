//----------------------------------------
// File:      hook.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/memory.hpp"
#include "hooks/patch.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

//----------------------------------------
// All registers of the game at the place of the hook. Changes are written back when the game continues.
//----------------------------------------
struct Registers {
  std::array<std::uint64_t, 32> r;
  std::array<double, 32> f;
  std::uint64_t lr, ctr, cr, xer;

  //----------------------------------------
  // The object that a register points to
  //----------------------------------------
  template <typename T>
  T& object(int number) const {
    return game::at<T>(game::Address{static_cast<std::uint32_t>(r[number])});
  }

  //----------------------------------------
  // The number in a register
  //----------------------------------------
  int integer(int number) const {
    return static_cast<int>(r[number]);
  }
};

//----------------------------------------
// Where the game continues after the hook
//----------------------------------------
enum class Next : std::uint64_t { original_instruction = 0 };

//----------------------------------------
// Continues somewhere else
//----------------------------------------
constexpr Next jump_to(game::Address address) {
  return Next{static_cast<std::uint32_t>(address)};
}

//----------------------------------------
// Only for a hook on the first instruction of a function: skips the whole function
//----------------------------------------
inline Next return_to_caller(const Registers& registers) {
  return Next{registers.lr};
}

//----------------------------------------
// A function that reacts to a hook. It runs before the original instruction.
//----------------------------------------
using Handler = Next (*)(Registers& game);

//----------------------------------------
// The stack while a handler runs. Functions may use 288 bytes below their stack pointer, so we stay away from them.
//----------------------------------------
namespace hook_stack {
  inline constexpr std::size_t registers = 96;
  inline constexpr std::size_t r = registers + offsetof(Registers, r);
  inline constexpr std::size_t f = registers + offsetof(Registers, f);
  inline constexpr std::size_t lr = registers + offsetof(Registers, lr);
  inline constexpr std::size_t ctr = registers + offsetof(Registers, ctr);
  inline constexpr std::size_t cr = registers + offsetof(Registers, cr);
  inline constexpr std::size_t xer = registers + offsetof(Registers, xer);
  inline constexpr std::size_t size = registers + sizeof(Registers) + 288;
  static_assert(size % 16 == 0, "the calling convention wants this");
} // namespace hook_stack

//----------------------------------------
// The first part of every hook. Only hook_entry() calls this and the next two.
//----------------------------------------
void save_registers();

//----------------------------------------
// The last part of a hook that continues with the original instruction
//----------------------------------------
void restore_registers();

//----------------------------------------
// The last part of a hook that continues somewhere else
//----------------------------------------
void jump_to_result();

//----------------------------------------
// The game jumps to this code. It saves all registers, calls the handler, restores the registers and runs the
// original instruction. The patcher puts that one into the gap at the end, together with the way back.
//
// A hook works at almost any instruction. Only the register ctr changes, and only after jump_to().
//----------------------------------------
template <Handler handler>
[[gnu::naked]] void hook_entry() {
  asm(R"(
    0:
      stdu    1, -%[size](1)
      std     0, %[r](1)
      mflr    0
      std     0, %[lr](1)
      bl      %[save_registers]
      bl      %[handler]
      nop
      cmpldi  3, 0
      beq     1f
      b       %[jump_to_result]
    1:
      bl      %[restore_registers]
      ld      0, %[lr](1)
      mtlr    0
      ld      0, %[r](1)
      addi    1, 1, %[size]
    2:
      .if     2b - 0b - %[gap_offset]
      .error  "original_instruction_offset in patch.hpp is wrong"
      .endif
      .space  %[gap_size]
  )"
      :
      : [size] "i"(hook_stack::size), [r] "i"(hook_stack::r), [lr] "i"(hook_stack::lr),
        [save_registers] "i"(save_registers), [handler] "i"(handler), [jump_to_result] "i"(jump_to_result),
        [restore_registers] "i"(restore_registers), [gap_offset] "i"(original_instruction_offset),
        [gap_size] "i"(original_instruction_size));
}
