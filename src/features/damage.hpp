// God mode, and sentries that can't be destroyed.
#pragma once

#include "game/structs.hpp"
#include "settings.hpp"

// Should this hit do nothing?
bool ignores_damage(const game::Entity& victim, int damage, const Settings& settings);

// Ends the life of a player, also in god mode.
void kill_player(game::Entity& player, game::Client& client);
