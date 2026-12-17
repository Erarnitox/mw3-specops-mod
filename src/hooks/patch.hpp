// One change to the game. The mod's file contains a list of them, and the patcher reads that list.
#pragma once

#include "game/memory.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

enum class PatchKind : std::uint32_t {
    instruction = 0, // `value` is the new instruction
    hook = 1,        // `value` is the address of our code, `original_slot` the gap for the original instruction
};

struct Patch {
    game::Address address;
    std::uint32_t original; // the patcher stops if the game has something else there
    PatchKind kind;
    std::uint32_t value;
    std::uint32_t original_slot;
    std::array<char, 44> reason;
};
static_assert(sizeof(Patch) == 64); // used in hooks.S and patcher/mod_file.cpp
