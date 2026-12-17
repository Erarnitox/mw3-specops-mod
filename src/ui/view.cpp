#include "ui/view.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

std::optional<View> View::of(int local_player) {
    const auto canvas = Canvas::current();
    if (!canvas || !game::in_match(local_player)) return std::nullopt;
    const auto number = game::player_number(local_player);
    const game::Viewport& viewport = *game_viewport(local_player);
    const auto usable = [](float size) { return size > 100.F && size < 5000.F; };
    if (!number || !usable(viewport.width) || !usable(viewport.height)) return std::nullopt;
    return View{*canvas, local_player, *number, viewport.width, viewport.height};
}

const game::PlayerState& View::player() const { return game::player_state(local_player); }
const game::Camera& View::camera() const { return game::camera(local_player); }

std::optional<Point> View::project(Vec3 point) const {
    const game::Camera& eye = camera();
    const Vec3 direction = point - eye.position;
    const float depth = dot(direction, eye.forward);
    if (!(depth > 4.F) || !(eye.tan_half_fov_x > .001F) || !(eye.tan_half_fov_y > .001F)) return std::nullopt;
    const Point result{width * .5F * (1.F - dot(direction, eye.left) / eye.tan_half_fov_x / depth),
                       height * .5F * (1.F - dot(direction, eye.up) / eye.tan_half_fov_y / depth)};
    if (!is_sane(result.x) || !is_sane(result.y)) return std::nullopt;
    return result;
}
