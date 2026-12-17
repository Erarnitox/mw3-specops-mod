//----------------------------------------
// File:      canvas.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "ui/canvas.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

#include <array>
#include <cstdint>

//----------------------------------------
// Values that the game expects for a text
//----------------------------------------
static constexpr std::int32_t whole_text = 0x7FFFFFFF;
static constexpr std::int32_t style_with_shadow = 3;

//----------------------------------------
// The first font that is loaded
//----------------------------------------
static const game::Font* find_font() {
  const game::Fonts& fonts = game::fonts();
  for (const auto font : {fonts.first_choice, fonts.second_choice, fonts.third_choice, game::screen().default_font}) {
    if (font && font->line_height > 0 && font->line_height < 200) return font.get();
  }
  return nullptr;
}

//----------------------------------------
// Both ends belong to the range
//----------------------------------------
static constexpr bool in_range(int value, int low, int high) {
  return value >= low && value <= high;
}

//----------------------------------------
// Everything is checked, because this already runs while the game starts
//----------------------------------------
std::optional<Canvas> Canvas::current() {
  const game::Screen& screen = game::screen();
  if (not in_range(screen.width, 320, 4096) || not in_range(screen.height, 240, 4096) || not screen.white_material)
    return std::nullopt;
  return Canvas{static_cast<float>(screen.width), static_cast<float>(screen.height), screen.white_material.get(),
                find_font()};
}

//----------------------------------------
// The game draws its white picture in our color
//----------------------------------------
void Canvas::rectangle(Box box, Color color) const {
  if (not (box.width > 0.0f && box.height > 0.0f)) return;
  game::draw_rect(box.x, box.y, box.width, box.height, 0.0f, 0.0f, 1.0f, 1.0f, &color.red, white_);
}

//----------------------------------------
// Each corner is a step. Nothing overlaps, because that would show in transparent colors.
//----------------------------------------
void Canvas::rounded_rectangle(Box box, float radius, Color color) const {
  const float step = radius / 3.0f;
  const float small = radius - step;
  rectangle({box.x + radius, box.y, box.width - 2.0f * radius, box.height}, color);
  rectangle({box.x, box.y + radius, radius, box.height - 2.0f * radius}, color);
  rectangle({box.right() - radius, box.y + radius, radius, box.height - 2.0f * radius}, color);
  rectangle({box.x + step, box.y + step, small, small}, color);
  rectangle({box.right() - radius, box.y + step, small, small}, color);
  rectangle({box.x + step, box.bottom() - radius, small, small}, color);
  rectangle({box.right() - radius, box.bottom() - radius, small, small}, color);
}

//----------------------------------------
// A thin rectangle that is turned
//----------------------------------------
void Canvas::line(Point from, Point to, float thickness, Color color) const {
  const float dx = to.x - from.x;
  const float dy = to.y - from.y;
  const float length = square_root(dx * dx + dy * dy);
  if (not (length > 0.5f)) return;
  const float side_x = dy / length * thickness * 0.5f;
  const float side_y = -dx / length * thickness * 0.5f;
  const std::array corners{from.x + side_x, from.y + side_y, to.x + side_x,   to.y + side_y,
                           to.x - side_x,   to.y - side_y,   from.x - side_x, from.y - side_y};
  game::draw_quad(corners.data(), &color.red, white_);
}

//----------------------------------------
// Pixels can be wider than high, for example on a screen with 640x480
//----------------------------------------
Canvas::Scale Canvas::text_scale(float size) const {
  const float scale = size / static_cast<float>(font_->line_height);
  return {scale * x(1.0f) / y(1.0f), scale};
}

//----------------------------------------
// Without a font there is no text
//----------------------------------------
float Canvas::text_width(const char* text, float size) const {
  if (not font_) return 0.0f;
  return static_cast<float>(game::text_width(text, whole_text, font_)) * text_scale(size).x;
}

//----------------------------------------
// The game wants the position of the line on which the letters stand
//----------------------------------------
void Canvas::text(const char* text, float x, float top, float size, Color color, Align align) const {
  if (not font_ || not *text) return;
  if (align == Align::center) x -= text_width(text, size) * 0.5f;
  if (align == Align::right) x -= text_width(text, size);
  const Scale scale = text_scale(size);
  const float baseline = top + size * 0.82f;
  game::draw_text(text, whole_text, font_, x, baseline, scale.x, scale.y, 0.0f, &color.red, style_with_shadow);
}
