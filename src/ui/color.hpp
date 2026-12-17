//----------------------------------------
// File:      color.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "settings.hpp"

#include <array>
#include <cstddef>

//----------------------------------------
// Red, green, blue and alpha from 0 to 1
//----------------------------------------
struct Color {
  float red, green, blue, alpha;

  //----------------------------------------
  // The same color, but more transparent
  //----------------------------------------
  constexpr Color faded(float factor) const {
    return {red, green, blue, alpha * factor};
  }
};

//----------------------------------------
// Colors with a fixed meaning
//----------------------------------------
namespace colors {
  inline constexpr Color white{1.0f, 1.0f, 1.0f, 1.0f};
  inline constexpr Color gray{0.6f, 0.62f, 0.66f, 1.0f};
  inline constexpr Color light_gray{0.7f, 0.72f, 0.76f, 1.0f};
  inline constexpr Color shadow{0.0f, 0.0f, 0.0f, 0.55f};
  inline constexpr Color panel{0.05f, 0.06f, 0.08f, 1.0f};
  inline constexpr Color warning{1.0f, 0.3f, 0.3f, 1.0f};
  inline constexpr Color enemy_visible{0.35f, 1.0f, 0.55f, 0.95f};
  inline constexpr Color enemy_hidden{1.0f, 0.33f, 0.38f, 0.85f};
} // namespace colors

//----------------------------------------
// The accent color that the player has chosen in the menu
//----------------------------------------
constexpr Color accent(Theme theme) {
  constexpr std::array<Color, choice_names::theme.size()> accents{{
    {0.20f, 0.85f, 1.0f, 1.0f},
    {0.66f, 0.45f, 1.0f, 1.0f},
    {0.55f, 1.0f, 0.35f, 1.0f},
    {1.0f, 0.72f, 0.20f, 1.0f},
    {1.0f, 0.30f, 0.35f, 1.0f},
  }};
  return accents[static_cast<std::size_t>(theme)];
}
