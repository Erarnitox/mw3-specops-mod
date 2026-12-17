//----------------------------------------
// File:      view.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "ui/canvas.hpp"

#include <optional>

//----------------------------------------
// One player's part of the screen and the camera behind it
//----------------------------------------
struct View {
  Canvas canvas;
  int local_player;  // 0 or 1 (split screen)
  int player_number; // among all players of the match
  float width;
  float height;

  //----------------------------------------
  // Empty while this player isn't in a match
  //----------------------------------------
  static std::optional<View> of(int local_player);

  //----------------------------------------
  // The player that this view belongs to
  //----------------------------------------
  const game::PlayerState& player() const;

  //----------------------------------------
  // The eyes of the player
  //----------------------------------------
  const game::Camera& camera() const;

  //----------------------------------------
  // Where a point of the level is on the screen. Empty if it is behind the camera.
  //----------------------------------------
  std::optional<Point> project(Vec3 point) const;
};
