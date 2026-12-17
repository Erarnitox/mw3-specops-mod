//----------------------------------------
// File:      hud.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/hud.hpp"

#include "game/world.hpp"
#include "support/text.hpp"

//----------------------------------------
// The dark edge makes it visible on bright walls
//----------------------------------------
void draw_center_dot(const View& view, const Settings& settings) {
  if (not settings.center_dot) return;
  const float size = view.canvas.y(2.0f);
  const Point center{view.width * 0.5f, view.height * 0.5f};
  view.canvas.rectangle({center.x - size, center.y - size, 2.0f * size, 2.0f * size}, {0.0f, 0.0f, 0.0f, 0.5f});
  view.canvas.rectangle({center.x - size * 0.5f, center.y - size * 0.5f, size, size}, accent(settings.theme));
}

//----------------------------------------
// The size is designed for 1280x720 and grows with the screen
//----------------------------------------
void draw_status_panel(const View& view, const Settings& settings, int enemies_alive) {
  if (not settings.status_panel || view.player().is_dead()) return;

  const Canvas& canvas = view.canvas;
  const Color accent_color = accent(settings.theme);
  const float width = canvas.x(430.0f);
  const float height = canvas.y(30.0f);
  const Box box{(view.width - width) * 0.5f, view.height * 0.95f - height, width, height};
  const float edge = canvas.x(6.0f);
  const float top = box.y + canvas.y(7.0f);
  const float size = canvas.y(16.0f);

  canvas.rounded_rectangle(box, canvas.y(6.0f), colors::panel.faded(0.72f));
  canvas.rectangle({box.x + edge, box.bottom() - canvas.y(2.0f), box.width - 2.0f * edge, canvas.y(2.0f)},
                   accent_color.faded(0.9f));

  const int health = view.player().health;
  const int full = view.player().max_health;
  const float share = full > 0 ? clamp(static_cast<float>(health) / static_cast<float>(full), 0.0f, 1.0f) : 1.0f;
  const Box bar{box.x + canvas.x(42.0f), box.y + canvas.y(11.0f), canvas.x(120.0f), canvas.y(8.0f)};
  canvas.text("HP", box.x + canvas.x(14.0f), top, size, colors::light_gray);
  canvas.rectangle(bar, colors::white.faded(0.14f));
  canvas.rectangle({bar.x, bar.y, bar.width * share, bar.height}, share > 0.35f ? accent_color : colors::warning);
  canvas.text((Text{} << health).c_str(), box.x + canvas.x(170.0f), top, size, colors::white);

  canvas.text((Text{} << "Enemies " << enemies_alive).c_str(), box.x + canvas.x(262.0f), top, size, colors::white,
              Align::center);

  const bool god_mode = settings.god_mode[view.player_number];
  canvas.text(god_mode ? "God on" : "God off", box.right() - canvas.x(14.0f), top, size,
              god_mode ? accent_color : colors::gray, Align::right);
}

//----------------------------------------
// The font is missing while the game starts
//----------------------------------------
void draw_watermark(const Canvas& canvas, const Settings& settings) {
  constexpr const char* name = "erarnitox.de";
  const float size = canvas.y(18.0f);
  const float text_width = canvas.text_width(name, size);
  if (text_width <= 0.0f) return;

  const float width = text_width + canvas.x(26.0f);
  const Box box{canvas.width() * 0.955f - width, canvas.height() * 0.045f, width, canvas.y(28.0f)};
  canvas.rectangle(box, canvas.y(6.0f), colors::panel.faded(0.70f));
  canvas.rectangle({box.x + canvas.x(8.0f), box.y + canvas.y(8.0f), canvas.x(3.0f), box.height - canvas.y(16.0f)},
                   accent(settings.theme));
  canvas.text(name, box.x + canvas.x(17.0f), box.y + canvas.y(5.0f), size, colors::white.faded(0.95f));
}

//----------------------------------------
// Only shows the display again if we have hidden it
//----------------------------------------
void GameHud::update(const Settings& settings) {
  const auto draw_hud = game::draw_hud();
  if (not draw_hud) return;
  if (settings.hide_game_hud) {
    draw_hud->value = false;
  } else if (hidden_by_us_) {
    draw_hud->value = true;
  }
  hidden_by_us_ = settings.hide_game_hud;
}
