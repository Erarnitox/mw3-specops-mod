#include "ui/canvas.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

#include <array>
#include <cstdint>

namespace {

constexpr std::int32_t whole_text = 0x7FFFFFFF;
constexpr std::int32_t style_with_shadow = 3;

const game::Font* find_font() {
    for (const game::Address address : game::address::fonts) {
        const auto font = game::at<game::Pointer<game::Font>>(address);
        if (font && font->line_height > 0 && font->line_height < 200) return font.get();
    }
    return nullptr;
}

constexpr bool in_range(int value, int low, int high) { return value >= low && value <= high; }

} // namespace

std::optional<Canvas> Canvas::current() {
    const auto width = game::at<std::int32_t>(game::address::screen_width);
    const auto height = game::at<std::int32_t>(game::address::screen_height);
    const auto white = game::at<game::Pointer<game::Material>>(game::address::white_material);
    if (!in_range(width, 320, 4096) || !in_range(height, 240, 4096) || !white) return std::nullopt;
    return Canvas{static_cast<float>(width), static_cast<float>(height), white.get(), find_font()};
}

void Canvas::rectangle(Box box, Color color) const {
    if (!(box.width > 0.F && box.height > 0.F)) return;
    game_draw_rect(box.x, box.y, box.width, box.height, 0.F, 0.F, 1.F, 1.F, &color.red, white_);
}

void Canvas::rounded_rectangle(Box box, float radius, Color color) const {
    // Each corner is a step. Nothing overlaps, because that would show in transparent colors.
    const float step = radius / 3.F;
    const float small = radius - step;
    rectangle({box.x + radius, box.y, box.width - 2.F * radius, box.height}, color);
    rectangle({box.x, box.y + radius, radius, box.height - 2.F * radius}, color);
    rectangle({box.right() - radius, box.y + radius, radius, box.height - 2.F * radius}, color);
    rectangle({box.x + step, box.y + step, small, small}, color);
    rectangle({box.right() - radius, box.y + step, small, small}, color);
    rectangle({box.x + step, box.bottom() - radius, small, small}, color);
    rectangle({box.right() - radius, box.bottom() - radius, small, small}, color);
}

void Canvas::line(Point from, Point to, float thickness, Color color) const {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float length = square_root(dx * dx + dy * dy);
    if (!(length > .5F)) return;
    const float side_x = dy / length * thickness * .5F;
    const float side_y = -dx / length * thickness * .5F;
    const std::array corners{from.x + side_x, from.y + side_y, to.x + side_x,   to.y + side_y,
                             to.x - side_x,   to.y - side_y,   from.x - side_x, from.y - side_y};
    game_draw_quad(corners.data(), &color.red, white_);
}

Canvas::Scale Canvas::text_scale(float size) const {
    const float scale = size / static_cast<float>(font_->line_height);
    return {scale * x(1.F) / y(1.F), scale};
}

float Canvas::text_width(const char* text, float size) const {
    if (!font_) return 0.F;
    return static_cast<float>(game_text_width(text, whole_text, font_)) * text_scale(size).x;
}

void Canvas::text(const char* text, float x, float top, float size, Color color, Align align) const {
    if (!font_ || !*text) return;
    if (align == Align::center) x -= text_width(text, size) * .5F;
    if (align == Align::right) x -= text_width(text, size);
    const Scale scale = text_scale(size);
    const float baseline = top + size * .82F;
    game_draw_text(text, whole_text, font_, x, baseline, scale.x, scale.y, 0.F, &color.red, style_with_shadow);
}
