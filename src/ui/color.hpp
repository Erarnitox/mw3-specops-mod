#pragma once

#include "settings.hpp"

#include <array>
#include <cstddef>

struct Color {
    float red, green, blue, alpha;

    constexpr Color faded(float factor) const { return {red, green, blue, alpha * factor}; }
};

namespace colors {
inline constexpr Color white{1.F, 1.F, 1.F, 1.F};
inline constexpr Color gray{.6F, .62F, .66F, 1.F};
inline constexpr Color light_gray{.7F, .72F, .76F, 1.F};
inline constexpr Color shadow{0.F, 0.F, 0.F, .55F};
inline constexpr Color panel{.05F, .06F, .08F, 1.F};
inline constexpr Color warning{1.F, .3F, .3F, 1.F};
inline constexpr Color enemy_visible{.35F, 1.F, .55F, .95F};
inline constexpr Color enemy_hidden{1.F, .33F, .38F, .85F};
} // namespace colors

constexpr Color accent(Theme theme) {
    constexpr std::array<Color, choice_names::theme.size()> accents{{
        {.20F, .85F, 1.F, 1.F},
        {.66F, .45F, 1.F, 1.F},
        {.55F, 1.F, .35F, 1.F},
        {1.F, .72F, .20F, 1.F},
        {1.F, .30F, .35F, 1.F},
    }};
    return accents[static_cast<std::size_t>(theme)];
}
