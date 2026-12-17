//----------------------------------------
// File:      world.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "game/world.hpp"

#include "game/functions.hpp"

#include <array>
#include <cstdint>

//----------------------------------------
// Questions about the running match
//----------------------------------------
namespace game {
  //----------------------------------------
  // The team of an entity, 0 if it has none. The numbers are the game's own.
  //----------------------------------------
  static int team_of(const Entity& entity) {
    if (entity.sentient) return entity.sentient->team;
    if (entity.vehicle) return entity.vehicle_team;
    return 0;
  }

  //----------------------------------------
  // Team 1 fights against 2 and 3, team 2 against 1 and 3, team 3 against 1 and 2
  //----------------------------------------
  static constexpr bool are_enemies(int team, int other_team) {
    const auto fights = [](int number) { return number >= 1 && number <= 3; };
    return fights(team) && fights(other_team) && team != other_team;
  }

  //----------------------------------------
  // The level only exists if this console is the host
  //----------------------------------------
  bool in_match(int local_player) {
    return local_player >= 0 && local_player < max_local_players &&
           at<Connection>(address_of("connections"), local_player).state == Connection::in_match &&
           level().entities.get() == &entity(0);
  }

  //----------------------------------------
  // Empty if the number makes no sense, for example while a level loads
  //----------------------------------------
  std::optional<int> player_number(int local_player) {
    const int number = player_state(local_player).player_number;
    if (number < 0 || number >= max_players) return std::nullopt;
    return number;
  }

  //----------------------------------------
  // Soldiers can be connected to a vehicle, too
  //----------------------------------------
  bool is_vehicle(const Entity& entity) {
    return not entity.sentient && entity.vehicle;
  }

  //----------------------------------------
  // Other things in the level can have health as well, so the type counts, too
  //----------------------------------------
  bool is_living_enemy_of(const Entity& player, const Entity& entity) {
    if (not entity.in_use || entity.health <= 0) return false;
    if (entity.type != Entity::type_soldier && not entity.vehicle) return false;
    return are_enemies(team_of(player), team_of(entity));
  }

  //----------------------------------------
  // There is one flag per player. The game sets it in the function at 0x12FA8.
  //----------------------------------------
  bool is_visible_to(int player_number, const Entity& entity) {
    constexpr std::uint32_t visible_to_player_0 = 0x80000;
    return (entity.flags & (visible_to_player_0 << player_number)) != 0;
  }

  //----------------------------------------
  // The drawn entity can be left over from another one that had the same number
  //----------------------------------------
  std::optional<Vec3> drawn_position(int entity_number) {
    const DrawnEntity& drawn = drawn_entity(entity_number);
    const Entity& real = entity(entity_number);
    if (drawn.number != entity_number || drawn.type != real.type) return std::nullopt;
    if (not within(drawn.origin - real.origin, 400.0f)) return std::nullopt;
    return drawn.origin;
  }

  //----------------------------------------
  // The game knows where the bones are, because it has to draw them
  //----------------------------------------
  std::optional<Vec3> drawn_head(int entity_number, int local_player) {
    void* bones = skeleton(entity_number, local_player);
    if (not bones) return std::nullopt;

    Vec3 head{};
    const std::uint16_t name = at<BoneNames>(address_of("bone_names")).head;
    if (not bone_position(&drawn_entity(entity_number), bones, name, &head)) return std::nullopt;
    return head;
  }
} // namespace game
