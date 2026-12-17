//----------------------------------------
// File:      enemy_list.hpp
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

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

//----------------------------------------
// Each kind has its own rules for health
//----------------------------------------
enum class EnemyKind : std::uint8_t { soldier, vehicle, helicopter };

//----------------------------------------
// What we remember about an enemy
//----------------------------------------
struct Enemy {
  std::int16_t number; // of the entity
  EnemyKind kind;
  bool has_head;    // false for vehicles and for soldiers that aren't drawn
  Vec3 head_offset; // from the origin, only if has_head
  int full_health;
  int first_seen; // level time in milliseconds

  //----------------------------------------
  // The entity in the game
  //----------------------------------------
  const game::Entity& entity() const;

  //----------------------------------------
  // 0 or less: dead, or a helicopter that is crashing
  //----------------------------------------
  int health() const;

  //----------------------------------------
  // Vehicles have no head and are wider
  //----------------------------------------
  bool is_vehicle() const {
    return kind != EnemyKind::soldier;
  }
};
static_assert(sizeof(Enemy) == 24, "there is little memory for variables, see mod.ld");

//----------------------------------------
// Finds all living enemies. The overlay, the aimbot and the status panel use the result.
//----------------------------------------
class EnemyList {
public:
  //----------------------------------------
  // Once per moment of input
  //----------------------------------------
  void update(int local_player);

  //----------------------------------------
  // After a match
  //----------------------------------------
  void clear() {
    count_ = 0;
  }

  //----------------------------------------
  // Sorted by entity number
  //----------------------------------------
  std::span<const Enemy> all() const {
    return {enemies_.data(), count_};
  }

  //----------------------------------------
  // Enemies can die after the last update
  //----------------------------------------
  int count_alive() const;

private:
  std::array<Enemy, 40> enemies_{};
  std::size_t count_ = 0;
};
