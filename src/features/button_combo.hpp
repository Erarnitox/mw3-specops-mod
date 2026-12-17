// L3 + R3 for 0.4 seconds: god mode off / on. For 3 seconds: the player dies, to end a round.
#pragma once

#include "game/structs.hpp"
#include "settings.hpp"

#include <array>

class ButtonCombo {
public:
    void update(game::Entity& player, game::Client& client, const game::UserCommand& command, Settings& settings);

private:
    enum class Progress : std::uint8_t { none, toggled, killed };

    struct Hold {
        int last_update = 0; // level time in milliseconds
        int start = 0;
        bool pressed = false;
        Progress progress = Progress::none;
    };

    std::array<Hold, game::max_players> holds_{};
};
