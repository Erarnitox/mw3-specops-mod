//----------------------------------------
// File:      mod.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "features/aimbot.hpp"
#include "features/button_combo.hpp"
#include "features/enemy_list.hpp"
#include "features/hud.hpp"
#include "features/menu.hpp"
#include "game/structs.hpp"
#include "settings.hpp"

//----------------------------------------
// Puts the features together. Only this class knows all of them, and they don't know each other.
//
// The functions are events of the game. hooks/hooks.cpp calls them.
//----------------------------------------
class Mod {
public:
  //----------------------------------------
  // For hooks that only need to know whether a feature is on
  //----------------------------------------
  const Settings& settings() const {
    return settings_;
  }

  //----------------------------------------
  // Every frame in a match, for each local player. The display of the game is drawn over it.
  //----------------------------------------
  void on_draw_below_hud(int local_player);

  //----------------------------------------
  // The same, after the display of the game
  //----------------------------------------
  void on_draw_above_hud(int local_player);

  //----------------------------------------
  // Every frame, also in the main menu
  //----------------------------------------
  void on_frame_end();

  //----------------------------------------
  // Before the input of a local player is used
  //----------------------------------------
  void on_input(int local_player, game::UserCommand& command);

  //----------------------------------------
  // A button was pressed or released. With the result true, the game must not see this button.
  //----------------------------------------
  bool on_button(int local_player, int button);

  //----------------------------------------
  // The game logic handles a player, also players on other consoles
  //----------------------------------------
  void on_player_think(game::Entity& player, game::Client& client, const game::UserCommand& command);

private:
  Settings settings_;
  EnemyList enemies_;
  Aimbot aimbot_;
  Menu menu_;
  GameHud game_hud_;
  ButtonCombo button_combo_;

  // The aim button of player 1
  bool aim_button_pressed_ = false;
  bool aim_in_command_ = false;

  //----------------------------------------
  // The button event comes first, but only the command knows about changed controls
  //----------------------------------------
  bool is_aiming() const {
    return aim_button_pressed_ || aim_in_command_;
  }
};

//----------------------------------------
// Only for hooks.cpp. Features get what they need as parameters.
//----------------------------------------
Mod& the_mod();
