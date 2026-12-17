//----------------------------------------
// File:      button_combo.hpp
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

#include <array>

//----------------------------------------
// L3 + R3 for 0.4 seconds: god mode off / on. For 3 seconds: the player dies, to end a round.
//----------------------------------------
class ButtonCombo {
public:
  //----------------------------------------
  // Once per command of a player
  //----------------------------------------
  void update(game::Entity& player, game::Client& client, const game::UserCommand& command, Settings& settings);

private:
  //----------------------------------------
  // What has already happened since the buttons were pressed
  //----------------------------------------
  enum class Progress : std::uint8_t { none, toggled, killed };

  //----------------------------------------
  // How long a player holds the buttons
  //----------------------------------------
  struct Hold {
    int last_update = 0; // level time in milliseconds
    int start = 0;
    bool pressed = false;
    Progress progress = Progress::none;
  };

  std::array<Hold, game::max_players> holds_{};
};
