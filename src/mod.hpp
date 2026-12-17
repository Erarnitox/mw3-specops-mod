// Puts the features together. Only this class knows all of them, and they don't know each other.
//
// The functions are events of the game. hooks/hooks.cpp calls them.
#pragma once

#include "features/aimbot.hpp"
#include "features/button_combo.hpp"
#include "features/enemy_list.hpp"
#include "features/hud.hpp"
#include "features/menu.hpp"
#include "game/structs.hpp"
#include "settings.hpp"

class Mod {
public:
    const Settings& settings() const { return settings_; }

    void on_draw_below_hud(int local_player);
    void on_draw_above_hud(int local_player);
    void on_frame_end(); // also in the main menu
    void on_input(int local_player, game::UserCommand& command);
    bool on_button(int local_player, int button); // true: the game must not see this button
    void on_player_think(game::Entity& player, game::Client& client, const game::UserCommand& command);

private:
    Settings settings_;
    EnemyList enemies_;
    Aimbot aimbot_;
    Menu menu_;
    GameHud game_hud_;
    ButtonCombo button_combo_;

    // The aim button of player 1. The button event comes first, but only the command knows about changed controls.
    bool aim_button_pressed_ = false;
    bool aim_in_command_ = false;
    bool is_aiming() const { return aim_button_pressed_ || aim_in_command_; }
};

Mod& the_mod(); // only for hooks.cpp. Features get what they need as parameters.
