// What a hook gets and returns.
#pragma once

#include "game/memory.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

// All registers of the game at the place of the hook. Changes are written back when the game continues.
struct Registers {
    std::array<std::uint64_t, 32> r;
    std::array<double, 32> f;
    std::uint64_t lr, ctr, cr, xer;

    template <typename T>
    T& object(int number) const {
        return game::at<T>(game::Address{static_cast<std::uint32_t>(r[number])});
    }
    int integer(int number) const { return static_cast<int>(r[number]); }
};
static_assert(offsetof(Registers, f) == 256 && offsetof(Registers, lr) == 512); // used in hooks.S

// Where the game continues after the hook.
enum class Next : std::uint64_t { original_instruction = 0 };

constexpr Next jump_to(game::Address address) { return Next{static_cast<std::uint32_t>(address)}; }

// Only for a hook on the first instruction of a function: skips the whole function.
inline Next return_to_caller(const Registers& registers) { return Next{registers.lr}; }
