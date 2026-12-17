#include "features/enemy_overlay.hpp"

#include "game/world.hpp"
#include "support/text.hpp"

namespace {

constexpr float meters_per_unit = .0254F; // the game measures in inches

struct Heights { // relative to the origin of the enemy
    float bottom, top;
};

Heights heights_of(const Enemy& enemy) {
    const game::Entity& entity = enemy.entity();
    const float center = entity.box_center.z;
    const float half = entity.box_half_size.z;
    Heights heights{enemy.is_vehicle() ? center - half : 0.F, center + half};
    if (enemy.has_head) heights.top = clamp(heights.top, enemy.head_offset.z + 9.F, enemy.head_offset.z + 24.F);
    if (!(heights.top - heights.bottom > 8.F)) heights.top = heights.bottom + 8.F;
    return heights;
}

// The box around an enemy on the screen. Empty if the enemy isn't on the screen.
std::optional<Box> box_around(const View& view, const Enemy& enemy, Vec3 origin) {
    const Heights heights = heights_of(enemy);
    if (!(heights.top - heights.bottom < 600.F)) return std::nullopt;
    const auto feet = view.project(origin + Vec3{0.F, 0.F, heights.bottom});
    const auto head = view.project(origin + Vec3{0.F, 0.F, heights.top});
    if (!feet || !head) return std::nullopt;

    const float height = max(feet->y - head->y, 4.F);
    const float width = height * (enemy.is_vehicle() ? 1.5F : .5F) * view.canvas.x(1.F) / view.canvas.y(1.F);
    const float center = (feet->x + head->x) * .5F;
    if (center < -width || center > view.width + width) return std::nullopt;
    if (feet->y < -height || head->y > view.height + height) return std::nullopt;
    return Box{center - width * .5F, head->y, width, height};
}

void draw_corners(const Canvas& canvas, Box box, Color color) {
    const float thick = max(1.F, canvas.y(2.F));
    const float across = max(3.F, box.width * .28F);
    const float down = max(3.F, box.height * .18F);
    for (const bool bottom : {false, true}) {
        for (const bool right : {false, true}) {
            canvas.rectangle(
                {right ? box.right() - across : box.x, bottom ? box.bottom() - thick : box.y, across, thick}, color);
            canvas.rectangle({right ? box.right() - thick : box.x, bottom ? box.bottom() - thick - down : box.y + thick,
                              thick, down},
                             color);
        }
    }
}

void draw_health_bar(const Canvas& canvas, Box box, const Enemy& enemy) {
    const auto health = static_cast<float>(enemy.health());
    const auto full = static_cast<float>(enemy.full_health);
    const float share = full > 0.F ? min(1.F, health / full) : 1.F;
    const Color green_to_red{min(1.F, 2.F - 2.F * share), min(1.F, .25F + 1.5F * share), .28F, .95F};

    const float width = max(box.width, canvas.x(34.F));
    const float height = max(3.F, canvas.y(4.F));
    const Box bar{box.center_x() - width * .5F, box.y - height - canvas.y(5.F), width, height};
    canvas.rectangle({bar.x - 1.F, bar.y - 1.F, bar.width + 2.F, bar.height + 2.F}, colors::shadow);
    canvas.rectangle({bar.x, bar.y, bar.width * share, bar.height}, green_to_red);
}

void draw_distance(const View& view, Box box, Vec3 origin) {
    const float meters = length(origin - view.camera().position) * meters_per_unit;
    const Text label = Text{} << static_cast<int>(meters + .5F) << "m";
    const Canvas& canvas = view.canvas;
    canvas.text(label.c_str(), box.center_x(), box.bottom() + canvas.y(2.F), canvas.y(14.F), colors::white.faded(.9F),
                Align::center);
}

void draw_enemy(const View& view, const Settings& settings, const Enemy& enemy) {
    const game::Entity& entity = enemy.entity();
    if (!game::is_living_enemy_of(game::entity(view.player_number), entity) || enemy.health() <= 0) return;
    const bool visible = game::is_visible_to(view.player_number, entity);
    if (settings.show_enemies == ShowEnemies::visible_only && !visible) return;

    const auto origin = game::drawn_position(enemy.number);
    if (!origin) return;
    const auto box = box_around(view, enemy, *origin);
    if (!box) return;

    const Canvas& canvas = view.canvas;
    const Color color = visible ? colors::enemy_visible : colors::enemy_hidden;
    if (settings.snap_lines) {
        Color line_color = color;
        line_color.alpha = .45F;
        canvas.line({view.width * .5F, view.height * .96F}, {box->center_x(), box->bottom()}, canvas.y(1.5F),
                    line_color);
    }
    if (settings.enemy_boxes) draw_corners(canvas, *box, color);
    if (settings.health_bars) draw_health_bar(canvas, *box, enemy);
    if (settings.distance) draw_distance(view, *box, *origin);
}

} // namespace

void draw_enemy_overlay(const View& view, const Settings& settings, const EnemyList& enemies) {
    for (const Enemy& enemy : enemies.all()) draw_enemy(view, settings, enemy);
}
