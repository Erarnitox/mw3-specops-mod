//----------------------------------------
// File:      enemy_overlay.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/enemy_overlay.hpp"

#include "game/world.hpp"
#include "support/text.hpp"

//----------------------------------------
// The game measures in inches
//----------------------------------------
static constexpr float meters_per_unit = 0.0254f;

//----------------------------------------
// Lower and upper end of an enemy, relative to its origin
//----------------------------------------
struct Heights {
  float bottom, top;
};

//----------------------------------------
// The box of the game doesn't move with the body, so the position of the head is better
//----------------------------------------
static Heights heights_of(const Enemy& enemy) {
  const game::Entity& entity = enemy.entity();
  const float center = entity.box_center.z;
  const float half = entity.box_half_size.z;
  
  Heights heights{enemy.is_vehicle() ? center - half : 0.0f, center + half};
  if (enemy.has_head)
  	heights.top = clamp(heights.top, enemy.head_offset.z + 9.0f, enemy.head_offset.z + 24.0f);
  
  if (not (heights.top - heights.bottom > 8.0f))
  	heights.top = heights.bottom + 8.0f;
  
  return heights;
}

//----------------------------------------
// The box around an enemy on the screen. Empty if the enemy isn't on the screen.
//----------------------------------------
static std::optional<Box> box_around(const View& view, const Enemy& enemy, Vec3 origin) {
  const Heights heights = heights_of(enemy);
  
  if (not (heights.top - heights.bottom < 600.0f)) 
  	return std::nullopt;
  
  const auto feet = view.project(origin + Vec3{0.0f, 0.0f, heights.bottom});
  const auto head = view.project(origin + Vec3{0.0f, 0.0f, heights.top});
  
  if (not feet || not head) 
  	return std::nullopt;

  const float height = max(feet->y - head->y, 4.0f);
  const float width = height*(enemy.is_vehicle() ? 1.5f : 0.5f) * view.canvas.x(1.0f) / view.canvas.y(1.0f);
  const float center = (feet->x + head->x) * 0.5f;
  
  if (center < -width || center > view.width + width)
  	return std::nullopt;
  
  if (feet->y < -height || head->y > view.height + height)
  	return std::nullopt;
  
  return Box{center - width * 0.5f, head->y, width, height};
}

//----------------------------------------
// Only the corners of the box, so that the enemy stays visible
//----------------------------------------
static void draw_corners(const Canvas& canvas, Box box, Color color) {
  const float thick = max(1.0f, canvas.y(2.0f));
  const float across = max(3.0f, box.width * 0.28f);
  const float down = max(3.0f, box.height * 0.18f);
  
  for (const bool bottom : {false, true}) {
    for (const bool right : {false, true}) {
      canvas.rectangle({right ? box.right() - across : box.x, bottom ? box.bottom() - thick : box.y, across, thick}, color);
      canvas.rectangle(
      	{right ? box.right() - thick : box.x, bottom ? box.bottom() - thick - down : box.y + thick, thick, down},
        color);
    }
  }
}

//----------------------------------------
// From green to red, above the box
//----------------------------------------
static void draw_health_bar(const Canvas& canvas, Box box, const Enemy& enemy) {
  const auto health = static_cast<float>(enemy.health());
  const auto full = static_cast<float>(enemy.full_health);
  const float share = full > 0.0f ? min(1.0f, health / full) : 1.0f;
  const Color green_to_red{min(1.0f, 2.0f - 2.0f * share), min(1.0f, 0.25f + 1.5f * share), 0.28f, 0.95f};

  const float width = max(box.width, canvas.x(34.0f));
  const float height = max(3.0f, canvas.y(4.0f));
  const Box bar{box.center_x() - width * 0.5f, box.y - height - canvas.y(5.0f), width, height};
  canvas.rectangle({bar.x - 1.0f, bar.y - 1.0f, bar.width + 2.0f, bar.height + 2.0f}, colors::shadow);
  canvas.rectangle({bar.x, bar.y, bar.width * share, bar.height}, green_to_red);
}

//----------------------------------------
// In meters, below the box
//----------------------------------------
static void draw_distance(const View& view, Box box, Vec3 origin) {
  const float meters = length(origin - view.camera().position) * meters_per_unit;
  const Text label = Text{} << static_cast<int>(meters + 0.5f) << "m";
  const Canvas& canvas = view.canvas;
  canvas.text(label.c_str(), box.center_x(), box.bottom() + canvas.y(2.0f), canvas.y(14.0f), colors::white.faded(0.9f),
              Align::center);
}

//----------------------------------------
// Everything about one enemy, as chosen in the menu
//----------------------------------------
static void draw_enemy(const View& view, const Settings& settings, const Enemy& enemy) {
  const game::Entity& entity = enemy.entity();
  if (not game::is_living_enemy_of(game::entity(view.player_number), entity) || enemy.health() <= 0) return;
  const bool visible = game::is_visible_to(view.player_number, entity);
  if (settings.show_enemies == ShowEnemies::visible_only && not visible) return;

  const auto origin = game::drawn_position(enemy.number);
  if (not origin) return;
  const auto box = box_around(view, enemy, *origin);
  if (not box) return;

  const Canvas& canvas = view.canvas;
  const Color color = visible ? colors::enemy_visible : colors::enemy_hidden;
  if (settings.snap_lines) {
    Color line_color = color;
    line_color.alpha = 0.45f;
    canvas.line({view.width * 0.5f, view.height * 0.96f}, {box->center_x(), box->bottom()}, canvas.y(1.5f), line_color);
  }
  if (settings.enemy_boxes) draw_corners(canvas, *box, color);
  if (settings.health_bars) draw_health_bar(canvas, *box, enemy);
  if (settings.distance) draw_distance(view, *box, *origin);
}

//----------------------------------------
// The list is from the last input, so every enemy is checked again
//----------------------------------------
void draw_enemy_overlay(const View& view, const Settings& settings, const EnemyList& enemies) {
  for (const Enemy& enemy : enemies.all()) 
  	draw_enemy(view, settings, enemy);
}
