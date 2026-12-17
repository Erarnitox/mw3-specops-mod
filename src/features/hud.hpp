//----------------------------------------
// File:      hud.hpp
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
// A dot in the middle of the screen
//----------------------------------------
void draw_center_dot(const View& view, const Settings& settings);

//----------------------------------------
// Health, number of enemies and god mode, at the lower edge
//----------------------------------------
void draw_status_panel(const View& view, const Settings& settings, int enemies_alive);

//----------------------------------------
// The name in the upper right corner, also in the main menu
//----------------------------------------
void draw_watermark(const Canvas& canvas, const Settings& settings);

//----------------------------------------
// Hides the display of the game
//----------------------------------------
class GameHud {
public:
  //----------------------------------------
  // Once per frame
  //----------------------------------------
  void update(const Settings& settings);

private:
  bool hidden_by_us_ = false;
};
