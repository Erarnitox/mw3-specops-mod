//----------------------------------------
// File:      function.hpp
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

#include <cstdint>
#include <type_traits>

//----------------------------------------
// Calls of functions that belong to the game
//----------------------------------------
namespace game {
  //----------------------------------------
  // Calls the function at `address` with the arguments that it gets itself.
  //
  // The game uses an older calling convention than clang (ELFv1 instead of ELFv2). Two things differ: r2 has to
  // point to the game's own table, and arguments 9 to 14 are in another place on the stack.
  //----------------------------------------
  template <Address address>
  [[gnu::naked]] void call_with_game_convention() {
    asm(R"(
      mflr    0
      std     0, 16(1)
      stdu    1, -%[frame](1)
      std     2, %[saved_r2](1)
      .irp    slot, 0, 8, 16, 24, 32, 40
      ld      11, %[our_argument_9] + \slot(1)
      std     11, %[game_argument_9] + \slot(1)
      .endr
      lis     2, %[toc]@ha
      addi    2, 2, %[toc]@l
      lis     12, %[address]@ha
      addi    12, 12, %[address]@l
      mtctr   12
      bctrl
      ld      2, %[saved_r2](1)
      addi    1, 1, %[frame]
      ld      0, 16(1)
      mtlr    0
      blr
    )"
        :
        : [frame] "i"(0xC0), [saved_r2] "i"(0xA8), [our_argument_9] "i"(0xC0 + 96), [game_argument_9] "i"(112),
          [toc] "i"(places::toc), [address] "i"(static_cast<std::uint32_t>(address)));
  }

  //----------------------------------------
  // A function of the game, for example Function<address_of("milliseconds"), std::int32_t()>
  //----------------------------------------
  template <Address address, typename Signature>
  struct Function;

  //----------------------------------------
  // Splits the signature into result and parameters, so that it can be called like any other function
  //----------------------------------------
  template <Address address, typename Result, typename... Parameters>
  struct Function<address, Result(Parameters...)> {
    //----------------------------------------
    // The game only fills 32 bits of the result register, so the rest has to be removed
    //----------------------------------------
    static Result operator()(Parameters... arguments) {
      using RawResult = std::conditional_t<std::is_void_v<Result>, void, std::uint64_t>;
      const auto call = reinterpret_cast<RawResult (*)(Parameters...)>(&call_with_game_convention<address>);

      if constexpr (std::is_void_v<Result>) {
        call(arguments...);
      } else {
        const auto result = static_cast<std::uint32_t>(call(arguments...));
        if constexpr (std::is_pointer_v<Result>) {
          return reinterpret_cast<Result>(static_cast<std::uintptr_t>(result));
        } else {
          return static_cast<Result>(result);
        }
      }
    }
  };
} // namespace game
