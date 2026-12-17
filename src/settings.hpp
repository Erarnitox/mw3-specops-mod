// Everything the player can change in the menu, with its value at the start of the game.
//
// A new setting needs two lines: one here and one in the list of rows in features/menu.cpp.
#pragma once

#include "game/structs.hpp"

#include <array>
#include <cstdint>
#include <span>

// A setting that every player of the match has for themselves.
using PerPlayer = std::array<bool, game::max_players>;

enum class ShowEnemies : std::uint8_t { all, visible_only };
enum class AimMode : std::uint8_t { off, while_aiming, always };
enum class AimTarget : std::uint8_t { head, body };
enum class AimSpeed : std::uint8_t { smooth, fast, instant };
enum class AimRange : std::uint8_t { narrow, medium, wide, everywhere };
enum class Theme : std::uint8_t { cyan, violet, lime, amber, red };

struct Settings {
    bool enemy_boxes = true;
    bool snap_lines = true;
    bool health_bars = true;
    bool distance = true;
    ShowEnemies show_enemies = ShowEnemies::all;

    AimMode aimbot = AimMode::while_aiming;
    AimTarget aim_target = AimTarget::head;
    AimSpeed aim_speed = AimSpeed::fast;
    AimRange aim_range = AimRange::medium;
    bool auto_fire = false;

    bool center_dot = true;
    bool status_panel = true;
    bool hide_game_hud = false;
    Theme theme = Theme::cyan;

    bool rapid_fire = true;
    bool no_recoil = true;
    bool unlimited_ammo = true;
    PerPlayer god_mode{true, true, true, true};
};

// The texts of the choices, in the order of the enum.
namespace choice_names {
inline constexpr std::array off_on{"Off", "On"};
inline constexpr std::array show_enemies{"All enemies", "Visible only"};
inline constexpr std::array aim_mode{"Off", "While aiming", "Always"};
inline constexpr std::array aim_target{"Head", "Body"};
inline constexpr std::array aim_speed{"Smooth", "Fast", "Instant"};
inline constexpr std::array aim_range{"Narrow", "Medium", "Wide", "Everywhere"};
inline constexpr std::array theme{"Cyan", "Violet", "Lime", "Amber", "Red"};
} // namespace choice_names

using Choices = std::span<const char* const>;

constexpr Choices choices_of(bool) { return choice_names::off_on; }
constexpr Choices choices_of(ShowEnemies) { return choice_names::show_enemies; }
constexpr Choices choices_of(AimMode) { return choice_names::aim_mode; }
constexpr Choices choices_of(AimTarget) { return choice_names::aim_target; }
constexpr Choices choices_of(AimSpeed) { return choice_names::aim_speed; }
constexpr Choices choices_of(AimRange) { return choice_names::aim_range; }
constexpr Choices choices_of(Theme) { return choice_names::theme; }
