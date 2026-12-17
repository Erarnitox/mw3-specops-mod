//----------------------------------------
// File:      main.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "free_space.hpp"
#include "game_version.hpp"
#include "patched_game.hpp"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <print>
#include <string_view>
#include <vector>

//----------------------------------------
// Puts the compiled mod into the game
//----------------------------------------
static void patch(const char* game_path, const char* mod_path, const char* result_path, UnknownVersion choice) {
  const ElfFile original{game_path};
  check_version(original, choice);

  const ElfFile mod{mod_path};
  PatchedGame game{original};
  game.make_room();
  game.add_code(mod);

  for (const PatchRequest& change : read_patches(mod)) {
    try {
      game.apply(change);
      std::println("  0x{:06X}  {}", change.address, change.reason);
    } catch (const std::exception& error) {
      if (choice == UnknownVersion::stop) throw;
      std::println(stderr, "warning: skipped 0x{:X} ({}): {}", change.address, change.reason, error.what());
    }
  }
  game.save(result_path);
}

//----------------------------------------
// The commands are used by CMakeLists.txt and mod.sh
//----------------------------------------
int main(int argc, char** argv) try {
  constexpr std::string_view risk_option = "--at-your-own-risk";
  std::vector<const char*> arguments{argv + 1, argv + argc};
  const bool at_own_risk = std::erase_if(arguments, [&](const char* text) { return text == risk_option; }) > 0;
  const std::string_view command = arguments.empty() ? "" : arguments[0];

  if (command == "patch" && arguments.size() == 4) {
    patch(arguments[1], arguments[2], arguments[3], at_own_risk ? UnknownVersion::go_ahead : UnknownVersion::stop);
  } else if (command == "find" && arguments.size() == 2) {
    print_places(ElfFile{arguments[1]});
  } else if (command == "space" && arguments.size() == 3) {
    save_linker_script(find_free_space(ElfFile{arguments[1]}), arguments[2]);
  } else {
    std::println(stderr,
                 "patcher patch <default.elf> <mod.elf> <patched.elf> [{}]   puts the mod into the game\n"
                 "patcher find  <default.elf>                prints the addresses for src/game/offsets.hpp\n"
                 "patcher space <default.elf> <memory.ld>    writes the free space of the game for the linker",
                 risk_option);
    return 2;
  }
  return 0;
} catch (const std::exception& error) {
  std::println(stderr, "patcher: {}", error.what());
  return 1;
}
