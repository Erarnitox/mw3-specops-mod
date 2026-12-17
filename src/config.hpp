// Numbers you may want to change. Settings with a row in the menu are in settings.hpp.
#pragma once

namespace config {

inline constexpr int max_sentries = 40;         // per match, the game allows 2
inline constexpr int turret_pool_size = 56;     // all turrets, also those of the map. The game has room for 32
inline constexpr int credit_multiplier = 10;    // Survival credits
inline constexpr float rapid_fire_delay = 0.3F; // time between shots, 1 = normal

static_assert(max_sentries < turret_pool_size, "leave some turrets for the map and the enemies");
static_assert(turret_pool_size % 8 == 0, "the game clears the pool in groups of 8");
static_assert(max_sentries < 256 && credit_multiplier < 256, "the scripts store these in one byte");

} // namespace config
