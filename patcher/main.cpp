// Puts the compiled mod into the game: patcher <default.elf> <mod.elf> <patched.elf> <patches.r2>
#include "patched_game.hpp"

#include <exception>
#include <print>
#include <span>

int main(int argc, char** argv) try {
    const std::span arguments{argv, static_cast<std::size_t>(argc)};
    if (arguments.size() != 5) {
        std::println(stderr, "usage: patcher <default.elf> <mod.elf> <patched.elf> <patches.r2>");
        return 2;
    }
    const ElfFile mod{arguments[2]};
    const auto patches = read_patches(mod);

    PatchedGame game{arguments[1]};
    game.make_room();
    game.add_code(mod);
    for (const auto& patch : patches) game.apply(patch);
    game.save(arguments[3]);
    game.save_radare2_script(arguments[4]);
    std::println("{} changes in the game, see {}", patches.size(), arguments[4]);
    return 0;
} catch (const std::exception& error) {
    std::println(stderr, "patcher: {}", error.what());
    return 1;
}
