// Draws shapes and text on the screen. Positions are in pixels.
#pragma once

#include "game/structs.hpp"
#include "ui/color.hpp"

#include <optional>

struct Point {
    float x, y;
};

struct Box {
    float x, y, width, height;

    constexpr float right() const { return x + width; }
    constexpr float bottom() const { return y + height; }
    constexpr float center_x() const { return x + width * .5F; }
};

enum class Align { left, center, right };

class Canvas {
public:
    // Empty while the game isn't ready to draw.
    static std::optional<Canvas> current();

    float width() const { return width_; }
    float height() const { return height_; }

    // Sizes are designed for 1280x720. These convert them to the real resolution.
    float x(float design) const { return design * width_ / 1280.F; }
    float y(float design) const { return design * height_ / 720.F; }

    void rectangle(Box box, Color color) const;
    void rounded_rectangle(Box box, float radius, Color color) const;
    void line(Point from, Point to, float thickness, Color color) const;

    // `top` is the upper edge of the text. With Align::right, the text ends at `x`.
    void text(const char* text, float x, float top, float size, Color color, Align align = Align::left) const;
    float text_width(const char* text, float size) const;

private:
    Canvas(float width, float height, const game::Material* white, const game::Font* font)
        : width_{width}, height_{height}, white_{white}, font_{font} {}

    struct Scale {
        float x, y;
    };
    Scale text_scale(float size) const;

    float width_;
    float height_;
    const game::Material* white_;
    const game::Font* font_; // can be missing while the game starts
};
