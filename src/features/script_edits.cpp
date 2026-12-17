//----------------------------------------
// File:      script_edits.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/script_edits.hpp"

#include "config.hpp"
#include "game/offsets.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

//----------------------------------------
// The new code. It has the same length as the signature in offsets.hpp that it replaces.
//----------------------------------------
namespace new_code {
  //----------------------------------------
  // can_buy_sentry(): skips the part that allows only one sentry per player in co-op
  //----------------------------------------
  inline constexpr std::array<std::uint8_t, 4> sentry_per_player{0x78, 0x00, 0x1B, 0x03};

  //----------------------------------------
  // can_buy_sentry(): the second byte is the number in "count < 2"
  //----------------------------------------
  inline constexpr std::array<std::uint8_t, 4> sentry_limit{0x04, config::max_sentries, 0x84, 0x01};

  //----------------------------------------
  // "credits += earned" becomes "credits += earned * 10". That is longer, so it also takes the place of the
  // instructions after it.
  //----------------------------------------
  inline constexpr std::array<std::uint8_t, 20> earn_credits{0x04, config::credit_multiplier,
                                                             0x8C, 0x45,
                                                             0x30, 0x39,
                                                             0xDB, 0x1D,
                                                             0x8A, 0x44,
                                                             0x39, 0xDB,
                                                             0x7B, 0x00,
                                                             0x00, 0x00,
                                                             0x1B, 0x00,
                                                             0x30, 0x0E};
} // namespace new_code

//----------------------------------------
// Replaces the code at one of the places, but only if the script contains exactly what we expect there
//----------------------------------------
template <std::size_t size>
static void replace(game::Script& script, std::span<const script_places::ScriptPlace> places,
                    const std::array<std::uint8_t, size>& signature, const std::array<std::uint8_t, size>& code) {
  for (const auto& place : places) {
    if (place.script_size != script.size_of_code || place.offset + size > place.script_size) continue;

    const std::span<std::uint8_t, size> found{script.code.get() + place.offset, size};
    if (std::ranges::equal(found, signature)) std::ranges::copy(code, found.begin());
  }
}

//----------------------------------------
// Most scripts are not ours, so usually nothing happens
//----------------------------------------
void edit_script(game::Script& script) {
  replace(script, script_places::sentry_per_player, script_places::sentry_per_player_signature,
          new_code::sentry_per_player);
  replace(script, script_places::sentry_limit, script_places::sentry_limit_signature, new_code::sentry_limit);
  replace(script, script_places::earn_credits, script_places::earn_credits_signature, new_code::earn_credits);
}
