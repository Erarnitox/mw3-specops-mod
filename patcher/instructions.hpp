// PowerPC branches, as far as the patcher needs them.
#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>

namespace ppc {

using Address = std::uint32_t;
using Instruction = std::uint32_t;

inline constexpr Instruction nop = 0x60000000;

// The number in the lowest bits, with its sign.
constexpr std::int32_t sign_extend(std::uint32_t value, int bits) {
    const int unused = 32 - bits;
    return static_cast<std::int32_t>(value << unused) >> unused;
}

// Unconditional branch. It reaches 32 MB in both directions.
constexpr Instruction branch(Address from, Address to, bool link = false) {
    const auto distance = static_cast<std::int32_t>(to - from);
    if (distance % 4 != 0 || sign_extend(static_cast<std::uint32_t>(distance), 26) != distance)
        throw std::out_of_range{"branch target is out of reach"};
    return 0x48000000U | (static_cast<std::uint32_t>(distance) & 0x03FFFFFCU) | (link ? 1U : 0U);
}

// Code for `slot` that does the same as the instruction that was at `site`, and then continues after it.
// Branches contain the distance to their target, so they have to be rebuilt.
constexpr std::array<Instruction, 4> moved(Instruction instruction, Address site, Address slot) {
    const std::uint32_t opcode = instruction >> 26;
    const bool absolute = instruction & 2;
    const bool link = instruction & 1;
    const Address next = site + 4;

    if (opcode == 18 && !absolute) { // b, bl
        const Address target = site + static_cast<std::uint32_t>(sign_extend(instruction & 0x03FFFFFCU, 26));
        return {branch(slot, target, link), branch(slot + 4, next), nop, nop};
    }
    if (opcode == 16 && !absolute) { // bc: reaches only 32 KB, so it jumps to a second branch
        if (link) throw std::invalid_argument{"a hook can't replace a conditional call"};
        const Address target = site + static_cast<std::uint32_t>(sign_extend(instruction & 0xFFFCU, 16));
        return {(instruction & 0xFFFF0000U) | 8U, branch(slot + 4, next), branch(slot + 8, target), nop};
    }
    return {instruction, branch(slot + 4, next), nop, nop};
}

} // namespace ppc
