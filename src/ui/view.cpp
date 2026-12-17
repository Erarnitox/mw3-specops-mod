//----------------------------------------
// File:      view.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "ui/view.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

//----------------------------------------
// The numbers are checked, because they make no sense while a level loads
//----------------------------------------
std::optional<View> View::of(int local_player) {
  const auto canvas = Canvas::current();
  if (not canvas || not game::in_match(local_player)) return std::nullopt;
  const auto number = game::player_number(local_player);
  const game::Viewport& viewport = *game::viewport(local_player);
  const auto usable = [](float size) { return size > 100.0f && size < 5000.0f; };
  if (not number || not usable(viewport.width) || not usable(viewport.height)) return std::nullopt;
  return View{*canvas, local_player, *number, viewport.width, viewport.height};
}

//----------------------------------------
// Always the current state
//----------------------------------------
const game::PlayerState& View::player() const {
  return game::player_state(local_player);
}

//----------------------------------------
// Always the current position
//----------------------------------------
const game::Camera& View::camera() const {
  return game::camera(local_player);
}

//----------------------------------------
// Things that are twice as far away are half as far from the middle of the screen
//----------------------------------------
std::optional<Point> View::project(Vec3 point) const {
  const game::Camera& eye = camera();
  const Vec3 direction = point - eye.position;
  const float depth = dot(direction, eye.forward);
  if (not (depth > 4.0f) || not (eye.tan_half_fov_x > 0.001f) || not (eye.tan_half_fov_y > 0.001f)) return std::nullopt;
  const Point result{width * 0.5f * (1.0f - dot(direction, eye.left) / eye.tan_half_fov_x / depth),
                     height * 0.5f * (1.0f - dot(direction, eye.up) / eye.tan_half_fov_y / depth)};
  if (not is_sane(result.x) || not is_sane(result.y)) return std::nullopt;
  return result;
}
