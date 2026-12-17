//----------------------------------------
// File:      menu.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "settings.hpp"
#include "ui/view.hpp"

//----------------------------------------
// The D-pad
//----------------------------------------
enum class MenuKey { up, down, left, right };

//----------------------------------------
// The settings menu: L1 + D-pad left opens it, the D-pad changes the settings
//----------------------------------------
class Menu {
public:
  //----------------------------------------
  // True if the menu used the button. The game must not see it then.
  //----------------------------------------
  bool press(MenuKey key, bool aiming, Settings& settings, int player_number);

  //----------------------------------------
  // The same for the end of the press
  //----------------------------------------
  bool release(MenuKey key);

  //----------------------------------------
  // At the end of a match
  //----------------------------------------
  void close() {
    open_ = false;
  }

  //----------------------------------------
  // Once per frame, also while the menu is closed
  //----------------------------------------
  void draw(const View& view, const Settings& settings);

private:
  //----------------------------------------
  // Moves everything a bit, depending on the time since the last frame
  //----------------------------------------
  void animate();

  bool open_ = false;
  int selected_ = 0;
  std::array<bool, 4> used_press_{}; // per key: its release belongs to the menu, too

  int last_draw_ = 0;      // in milliseconds
  float opened_ = 0.0f;    // 0 = closed, 1 = open
  float highlight_ = 0.0f; // row of the moving highlight
};
