//----------------------------------------
// File:      canvas.hpp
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
#include "ui/color.hpp"

#include <optional>

//----------------------------------------
// A position on the screen
//----------------------------------------
struct Point {
  float x, y;
};

//----------------------------------------
// A rectangle on the screen
//----------------------------------------
struct Box {
  float x, y, width, height;

  //----------------------------------------
  // The right edge
  //----------------------------------------
  constexpr float right() const {
    return x + width;
  }

  //----------------------------------------
  // The lower edge
  //----------------------------------------
  constexpr float bottom() const {
    return y + height;
  }

  //----------------------------------------
  // The middle between left and right
  //----------------------------------------
  constexpr float center_x() const {
    return x + width * 0.5f;
  }
};

//----------------------------------------
// Which part of a text is at its position
//----------------------------------------
enum class Align { left, center, right };

//----------------------------------------
// Draws shapes and text on the screen. Positions are in pixels.
//----------------------------------------
class Canvas {
public:
  //----------------------------------------
  // Empty while the game isn't ready to draw
  //----------------------------------------
  static std::optional<Canvas> current();

  //----------------------------------------
  // Width of the whole screen
  //----------------------------------------
  float width() const {
    return width_;
  }

  //----------------------------------------
  // Height of the whole screen
  //----------------------------------------
  float height() const {
    return height_;
  }

  //----------------------------------------
  // Sizes are designed for 1280x720. This converts a width to the real resolution.
  //----------------------------------------
  float x(float design) const {
    return design * width_ / 1280.0f;
  }

  //----------------------------------------
  // The same for a height
  //----------------------------------------
  float y(float design) const {
    return design * height_ / 720.0f;
  }

  //----------------------------------------
  // An area with one color
  //----------------------------------------
  void rectangle(Box box, Color color) const;

  //----------------------------------------
  // The same with rounded corners
  //----------------------------------------
  void rounded_rectangle(Box box, float radius, Color color) const;

  //----------------------------------------
  // A line from one point to another
  //----------------------------------------
  void line(Point from, Point to, float thickness, Color color) const;

  //----------------------------------------
  // `top` is the upper edge of the text. With Align::right, the text ends at `x`.
  //----------------------------------------
  void text(const char* text, float x, float top, float size, Color color, Align align = Align::left) const;

  //----------------------------------------
  // How wide the text will be
  //----------------------------------------
  float text_width(const char* text, float size) const;

private:
  //----------------------------------------
  // Only current() creates a canvas
  //----------------------------------------
  Canvas(float width, float height, const game::Material* white, const game::Font* font)
      : width_{width}, height_{height}, white_{white}, font_{font} {
  }

  //----------------------------------------
  // The size of a text as the game wants it
  //----------------------------------------
  struct Scale {
    float x, y;
  };

  //----------------------------------------
  // Converts the height of a text
  //----------------------------------------
  Scale text_scale(float size) const;

  float width_;
  float height_;
  const game::Material* white_;
  const game::Font* font_; // can be missing while the game starts
};
