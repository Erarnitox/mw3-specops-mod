//----------------------------------------
// File:      damage.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/structs.hpp"
#include "settings.hpp"

//----------------------------------------
// God mode, and sentries that can't be destroyed: should this hit do nothing?
//----------------------------------------
bool ignores_damage(const game::Entity& victim, int damage, const Settings& settings);

//----------------------------------------
// Ends the life of a player, also in god mode
//----------------------------------------
void kill_player(game::Entity& player, game::Client& client);
