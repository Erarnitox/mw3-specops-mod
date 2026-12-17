#include "mod.hpp"

#include "features/enemy_overlay.hpp"
#include "game/world.hpp"

#include <cstddef>
#include <new>
#include <optional>

void Mod::on_draw_below_hud(int local_player) {
    const auto view = View::of(local_player);
    if (!view || view->player().is_dead()) return;
    draw_enemy_overlay(*view, settings_, enemies_);
    draw_center_dot(*view, settings_);
}

void Mod::on_draw_above_hud(int local_player) {
    const auto view = View::of(local_player);
    if (!view) return;
    draw_status_panel(*view, settings_, enemies_.count_alive());
    if (local_player == 0) {
        game_hud_.update(settings_);
        menu_.draw(*view, settings_);
    }
}

void Mod::on_frame_end() {
    if (const auto canvas = Canvas::current()) draw_watermark(*canvas, settings_);
}

void Mod::on_input(int local_player, game::UserCommand& command) {
    if (local_player < 0 || local_player >= game::max_local_players) return;
    if (!game::in_match(local_player)) {
        enemies_.clear();
        aimbot_.forget_target(local_player);
        if (local_player == 0) aim_button_pressed_ = aim_in_command_ = false;
        return;
    }
    bool aiming = command.any_pressed(game::UserCommand::aim);
    if (local_player == 0) {
        aim_in_command_ = aiming;
        aiming = is_aiming();
    }
    enemies_.update(local_player);
    aimbot_.update(local_player, aiming, settings_, enemies_, command);
}

namespace {

// The game's numbers for button events: this one means pressed, the next one released.
enum Button {
    button_aim = 13,
    button_aim_akimbo = 29,
    button_up = 15,
    button_down = 17,
    button_left = 19,
    button_right = 21
};

std::optional<MenuKey> menu_key(int button) {
    switch (button) {
    case button_up: return MenuKey::up;
    case button_down: return MenuKey::down;
    case button_left: return MenuKey::left;
    case button_right: return MenuKey::right;
    default: return std::nullopt;
    }
}

} // namespace

bool Mod::on_button(int local_player, int button) {
    if (local_player != 0) return false; // the menu belongs to player 1

    const bool pressed = button % 2 != 0;
    if (!pressed) --button;
    if (button == button_aim || button == button_aim_akimbo) aim_button_pressed_ = pressed;

    const auto key = menu_key(button);
    if (!key) return false;
    if (!pressed) return menu_.release(*key);
    if (!game::in_match(local_player)) {
        menu_.close();
        return false;
    }
    return menu_.press(*key, is_aiming(), settings_, game::player_number(local_player).value_or(0));
}

void Mod::on_player_think(game::Entity& player, game::Client& client, const game::UserCommand& command) {
    button_combo_.update(player, client, command, settings_);
}

// Nothing runs our constructors when the game starts, and our file can't contain variables with a start value,
// only memory full of zeros. So the first hook that needs the mod creates it.
Mod& the_mod() {
    alignas(Mod) static std::byte memory[sizeof(Mod)];
    static Mod* mod;
    if (!mod) mod = new (memory) Mod{};
    return *mod;
}
