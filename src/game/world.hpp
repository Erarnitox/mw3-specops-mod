//----------------------------------------
// File:      world.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/memory.hpp"
#include "game/structs.hpp"

#include <optional>

//----------------------------------------
// The variables of the game, and questions about the running match. The addresses
// are in offsets.hpp.
//----------------------------------------
namespace game {
  //----------------------------------------
  // The running level
  //----------------------------------------
  inline Level& level() {
    return at<Level>(address_of("level"));
  }

  //----------------------------------------
  // An object in the level
  //----------------------------------------
  inline Entity& entity(int number) {
    return at<Entity>(address_of("entities"), number);
  }

  //----------------------------------------
  // The same object, as it is drawn
  //----------------------------------------
  inline DrawnEntity& drawn_entity(int number) {
    return at<DrawnEntity>(address_of("drawn_entities"), number);
  }

  //----------------------------------------
  // A player in front of this console
  //----------------------------------------
  inline PlayerState& player_state(int local_player) {
    return at<LocalView>(address_of("local_views"), local_player).player;
  }

  //----------------------------------------
  // The eyes of a local player
  //----------------------------------------
  inline Camera& camera(int local_player) {
    return at<LocalView>(address_of("local_views"), local_player).camera;
  }

  //----------------------------------------
  // The view angles that a local player controls
  //----------------------------------------
  inline InputState& input_state(int local_player) {
    return at<InputState>(address_of("input_states"), local_player);
  }

  //----------------------------------------
  // The whole screen
  //----------------------------------------
  inline Screen& screen() {
    return at<Screen>(address_of("screen"));
  }

  //----------------------------------------
  // The loaded fonts
  //----------------------------------------
  inline Fonts& fonts() {
    return at<Fonts>(address_of("fonts"));
  }

  //----------------------------------------
  // The setting that shows the game's own display. Can be missing while the game starts.
  //----------------------------------------
  inline Pointer<BoolDvar> draw_hud() {
    return at<Pointer<BoolDvar>>(address_of("draw_hud"));
  }

  //----------------------------------------
  // Is this player in a match that runs on this console?
  //----------------------------------------
  bool in_match(int local_player);

  //----------------------------------------
  // Number of the player among all players of the match. Player 1 of the host has number 0.
  //----------------------------------------
  std::optional<int> player_number(int local_player);

  //----------------------------------------
  // Vehicles include helicopters
  //----------------------------------------
  bool is_vehicle(const Entity& entity);

  //----------------------------------------
  // Is the entity alive and in a team that fights against the player?
  //----------------------------------------
  bool is_living_enemy_of(const Entity& player, const Entity& entity);

  //----------------------------------------
  // Did the game's own line of sight check reach this entity?
  //----------------------------------------
  bool is_visible_to(int player_number, const Entity& entity);

  //----------------------------------------
  // Where the entity is drawn right now. Empty if it isn't drawn.
  //----------------------------------------
  std::optional<Vec3> drawn_position(int entity_number);

  //----------------------------------------
  // Where the head of a soldier is drawn right now
  //----------------------------------------
  std::optional<Vec3> drawn_head(int entity_number, int local_player);
} // namespace game
