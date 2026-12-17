//----------------------------------------
// File:      damage.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/damage.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

//----------------------------------------
// The game's script function kill() uses the same number
//----------------------------------------
static constexpr int deadly_damage = 0x3FFFFFFF;

//----------------------------------------
// Only for sentries. Turrets of the level and of enemies have no player as owner.
//----------------------------------------
static bool belongs_to_player(const game::Entity& entity) {
  return entity.owner < game::Entity::nobody && game::entity(entity.owner).client;
}

//----------------------------------------
// Players and sentries are protected, everything else takes damage
//----------------------------------------
bool ignores_damage(const game::Entity& victim, int damage, const Settings& settings) {
  if (not victim.client) return victim.turret && belongs_to_player(victim);
  if (damage == deadly_damage) return false;
  const int number = victim.client->number;
  return number < 0 || number >= game::max_players || settings.god_mode[number];
}

//----------------------------------------
// Prepares the player in the same way as the script function kill() (0x179918)
//----------------------------------------
void kill_player(game::Entity& player, game::Client& client) {
  constexpr std::uint32_t god_mode_flags = 0x3;
  if (player.health <= 0) return;

  player.takes_damage = 1;
  client.unknown_af02 = 0;
  player.flags &= ~god_mode_flags;
  const Vec3 point = player.origin;
  game::damage(&player, nullptr, nullptr, nullptr, &point, deadly_damage, 0, 0, 0, 0, 0, 0, 0);
}
