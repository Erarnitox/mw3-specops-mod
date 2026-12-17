// Changes of single instructions. They need no code of ours.
#include "hooks/patch.hpp"

#include "config.hpp"

namespace {

using game::Address;

consteval Patch instruction(std::uint32_t address, std::uint32_t original, std::uint32_t changed, const char* reason) {
    Patch patch{Address{address}, original, PatchKind::instruction, changed, 0, {}};
    for (std::size_t i = 0; reason[i]; ++i) patch.reason[i] = reason[i]; // too long: error while compiling
    return patch;
}

// A conditional branch that is now always taken.
consteval Patch always_branch(std::uint32_t address, std::uint32_t original, const char* reason) {
    constexpr std::uint32_t distance = 0xFFFC;
    return instruction(address, original, 0x48000000 | (original & distance), reason);
}

// The number in the lower half of an instruction, such as 0x20 in "cmpwi r3, 0x20".
consteval Patch new_number(std::uint32_t address, std::uint32_t original, std::uint32_t number, const char* reason) {
    return instruction(address, original, (original & 0xFFFF0000) | (number & 0xFFFF), reason);
}

// The game has memory for 32 turrets and stops with an error after that. We give it a larger place. An address is
// loaded in two halves. The lower one is signed, so the upper one has to be one higher if the lower is negative.
constexpr std::uint32_t turret_size = 0x100;
[[gnu::section(".bss.turret_pool"), gnu::used]] std::byte turret_memory[config::turret_pool_size * turret_size];

constexpr std::uint32_t end_of_memory = 0x25B0000; // mod.ld puts turret_memory directly before this
constexpr std::uint32_t turret_pool = end_of_memory - sizeof(turret_memory);
constexpr std::uint32_t upper = (turret_pool + 0x8000) >> 16;
constexpr std::uint32_t lower = turret_pool & 0xFFFF;
constexpr std::uint32_t size = config::turret_pool_size;

[[gnu::section(".patches"), gnu::used]] constexpr Patch patches[]{
    always_branch(0x1A5E14, 0x41820024, "any player may use a sentry"),
    always_branch(0x308874, 0x41860010, "sentry: no slope limit"),
    always_branch(0x308990, 0x4082000C, "sentry: no free space needed around it"),

    new_number(0x19F7F0, 0x3C600169, upper, "turret pool: address (init)"),
    new_number(0x19F7FC, 0x306337E0, lower, "turret pool: address (init)"),
    new_number(0x19F7F4, 0x38C00004, size / 8, "turret pool: size (init, groups of 8)"),
    new_number(0x1A6278, 0x3C600169, upper, "turret pool: address (free slot check)"),
    new_number(0x1A6280, 0x306337E0, lower, "turret pool: address (free slot check)"),
    new_number(0x1A62A8, 0x2C060020, size, "turret pool: size (free slot check)"),
    new_number(0x1A6310, 0x3C800169, upper, "turret pool: address (spawn)"),
    new_number(0x1A6330, 0x308437E0, lower, "turret pool: address (spawn)"),
    new_number(0x1A634C, 0x2C030020, size, "turret pool: size (spawn)"),
    new_number(0x1A6354, 0x2C030020, size, "turret pool: size (spawn)"),
    new_number(0x1A6368, 0x38A00020, size, "turret pool: size (error text)"),
    new_number(0x199F1C, 0x281E0020, size, "turret pool: size (save check)"),
    new_number(0x19A89C, 0x28030020, size, "turret pool: size (load check)"),
};

} // namespace
