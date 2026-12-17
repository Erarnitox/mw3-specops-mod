#include "features/hud.hpp"

#include "game/world.hpp"
#include "support/text.hpp"

void draw_center_dot(const View& view, const Settings& settings) {
    if (!settings.center_dot) return;
    const float size = view.canvas.y(2.F);
    const Point center{view.width * .5F, view.height * .5F};
    view.canvas.rectangle({center.x - size, center.y - size, 2.F * size, 2.F * size}, {0.F, 0.F, 0.F, .5F});
    view.canvas.rectangle({center.x - size * .5F, center.y - size * .5F, size, size}, accent(settings.theme));
}

void draw_status_panel(const View& view, const Settings& settings, int enemies_alive) {
    if (!settings.status_panel || view.player().is_dead()) return;

    const Canvas& canvas = view.canvas;
    const Color accent_color = accent(settings.theme);
    const float width = canvas.x(430.F);
    const float height = canvas.y(30.F);
    const Box box{(view.width - width) * .5F, view.height * .95F - height, width, height};
    const float edge = canvas.x(6.F);
    const float top = box.y + canvas.y(7.F);
    const float size = canvas.y(16.F);

    canvas.rounded_rectangle(box, canvas.y(6.F), colors::panel.faded(.72F));
    canvas.rectangle({box.x + edge, box.bottom() - canvas.y(2.F), box.width - 2.F * edge, canvas.y(2.F)},
                     accent_color.faded(.9F));

    const int health = view.player().health;
    const int full = view.player().max_health;
    const float share = full > 0 ? clamp(static_cast<float>(health) / static_cast<float>(full), 0.F, 1.F) : 1.F;
    const Box bar{box.x + canvas.x(42.F), box.y + canvas.y(11.F), canvas.x(120.F), canvas.y(8.F)};
    canvas.text("HP", box.x + canvas.x(14.F), top, size, colors::light_gray);
    canvas.rectangle(bar, colors::white.faded(.14F));
    canvas.rectangle({bar.x, bar.y, bar.width * share, bar.height}, share > .35F ? accent_color : colors::warning);
    canvas.text((Text{} << health).c_str(), box.x + canvas.x(170.F), top, size, colors::white);

    canvas.text((Text{} << "Enemies " << enemies_alive).c_str(), box.x + canvas.x(262.F), top, size, colors::white,
                Align::center);

    const bool god_mode = settings.god_mode[view.player_number];
    canvas.text(god_mode ? "God on" : "God off", box.right() - canvas.x(14.F), top, size,
                god_mode ? accent_color : colors::gray, Align::right);
}

void draw_watermark(const Canvas& canvas, const Settings& settings) {
    constexpr const char* name = "erarnitox.de";
    const float size = canvas.y(18.F);
    const float text_width = canvas.text_width(name, size);
    if (text_width <= 0.F) return; // no font yet

    const float width = text_width + canvas.x(26.F);
    const Box box{canvas.width() * .955F - width, canvas.height() * .045F, width, canvas.y(28.F)};
    canvas.rounded_rectangle(box, canvas.y(6.F), colors::panel.faded(.70F));
    canvas.rectangle({box.x + canvas.x(8.F), box.y + canvas.y(8.F), canvas.x(3.F), box.height - canvas.y(16.F)},
                     accent(settings.theme));
    canvas.text(name, box.x + canvas.x(17.F), box.y + canvas.y(5.F), size, colors::white.faded(.95F));
}

void GameHud::update(const Settings& settings) {
    const auto draw_hud = game::at<game::Pointer<game::BoolDvar>>(game::address::draw_hud);
    if (!draw_hud) return;
    if (settings.hide_game_hud) {
        draw_hud->value = false;
    } else if (hidden_by_us_) {
        draw_hud->value = true;
    }
    hidden_by_us_ = settings.hide_game_hud;
}
