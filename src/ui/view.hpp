// One player's part of the screen and the camera behind it.
#pragma once

#include "ui/canvas.hpp"

#include <optional>

struct View {
    Canvas canvas;
    int local_player;  // 0 or 1 (split screen)
    int player_number; // among all players of the match
    float width;
    float height;

    // Empty while this player isn't in a match.
    static std::optional<View> of(int local_player);

    const game::PlayerState& player() const;
    const game::Camera& camera() const;

    // Where a point of the level is on the screen. Empty if it is behind the camera.
    std::optional<Point> project(Vec3 point) const;
};
