//----------------------------------------
// File:      game_version.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "game_version.hpp"

#include "signature.hpp"

#include "game/offsets.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <format>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

//----------------------------------------
// A table of offsets.hpp with its name there
//----------------------------------------
struct PlaceTable {
  std::string_view name;
  std::span<const Place> places;
};
static constexpr std::array tables{
  PlaceTable{"functions", places::functions},
  PlaceTable{"variables", places::variables},
  PlaceTable{"hooks", places::hooks},
  PlaceTable{"patches", places::patches},
};

//----------------------------------------
// Every address that fits to the signature of a place
//----------------------------------------
static std::vector<std::uint32_t> search(const ElfFile& game, const Place& place) {
  const auto code = game.segments().at(0);
  return Signature{place.signature}.find_in(game.bytes(code.offset, code.file_size),
                                            static_cast<std::uint32_t>(code.address));
}

//----------------------------------------
// The entry point is not a function but a descriptor: address of the function, then its value for r2
//----------------------------------------
static std::uint32_t find_toc(const ElfFile& game) {
  return static_cast<std::uint32_t>(big_endian(game.bytes(game.offset_of(game.entry_point() + 4, 4), 4)));
}

//----------------------------------------
// The difference to offsets.hpp in words. Empty if there is none.
//----------------------------------------
static std::string difference(const Place& place, const std::vector<std::uint32_t>& found) {
  if (found.empty()) return "NOT FOUND, please search it by hand";
  if (found.size() > 1) {
    std::string text = "NOT UNIQUE, please choose:";
    for (const std::uint32_t address : found) text += std::format(" 0x{:X}", address);
    return text;
  }
  return found[0] == place.address ? "" : std::format("was 0x{:X}", place.address);
}

//----------------------------------------
// The problems go to stderr, because they are no result
//----------------------------------------
void check_version(const ElfFile& game, UnknownVersion choice) {
  int problems = 0;
  const auto report = [&](std::string_view name, const std::string& text) {
    std::println(stderr, "  {}: {}", name, text);
    ++problems;
  };

  if (find_toc(game) != places::toc)
    report("toc", std::format("expected 0x{:X}, found 0x{:X}", places::toc, find_toc(game)));
  for (const PlaceTable& table : tables) {
    for (const Place& place : table.places) {
      const auto found = search(game, place);
      if (difference(place, found).empty()) continue;
      report(place.name, found.size() == 1 ? std::format("expected 0x{:X}, found 0x{:X}", place.address, found[0])
                                           : difference(place, found));
    }
  }
  if (problems == 0) return;

  if (choice == UnknownVersion::stop)
    throw std::runtime_error{std::format(
      "{} places are different: this is another version of the game.\n"
      "  Get the new addresses with ./mod.sh find, see \"Adjust for other versions\" in docs/development.md,\n"
      "  or go ahead at your own risk: ./mod.sh build --at-your-own-risk",
      problems)};
  std::println(stderr, "warning: {} places are different. Going ahead at your own risk: the game will probably crash",
               problems);
}

//----------------------------------------
// The output has the same form as offsets.hpp, so that it can be copied
//----------------------------------------
void print_places(const ElfFile& game) {
  int missing = 0;
  std::println("  inline constexpr std::uint32_t toc = 0x{:X};", find_toc(game));

  for (const PlaceTable& table : tables) {
    std::println("\n  inline constexpr std::array {}{{", table.name);
    for (const Place& place : table.places) {
      const auto found = search(game, place);
      const std::string comment = difference(place, found);
      if (found.size() != 1) ++missing;
      std::println("    Place{{\"{}\", 0x{:X}, \"{}\"}},{}", place.name, found.size() == 1 ? found[0] : place.address,
                   place.signature, comment.empty() ? "" : " // " + comment);
    }
    std::println("  }};");
  }
  std::println(stderr, "\n{}",
               missing == 0 ? "Everything was found." : std::format("{} places need your help.", missing));
}
