//----------------------------------------
// File:      aimbot.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "features/enemy_list.hpp"
#include "game/structs.hpp"
#include "settings.hpp"

#include <array>

//----------------------------------------
// Turns the view to the visible enemy that is nearest to the crosshair
//----------------------------------------
class Aimbot {
public:
  //----------------------------------------
  // Once per moment of input. Can add the fire button to the command.
  //----------------------------------------
  void update(int local_player, bool aiming, const Settings& settings, const EnemyList& enemies,
              game::UserCommand& command);

  //----------------------------------------
  // Otherwise the aimbot prefers to stay on the same enemy
  //----------------------------------------
  void forget_target(int local_player) {
    targets_[local_player] = nobody;
  }

private:
  static constexpr int nobody = -1;

  std::array<int, game::max_local_players> targets_{nobody, nobody}; // entity numbers
};
