// Turns the view to the visible enemy that is nearest to the crosshair.
#pragma once

#include "features/enemy_list.hpp"
#include "game/structs.hpp"
#include "settings.hpp"

#include <array>

class Aimbot {
public:
    void update(int local_player, bool aiming, const Settings& settings, const EnemyList& enemies,
                game::UserCommand& command);
    void forget_target(int local_player) { targets_[local_player] = nobody; }

private:
    static constexpr int nobody = -1;

    std::array<int, game::max_local_players> targets_{nobody, nobody}; // entity numbers
};
