// Questions about the running match. This is the only file with addresses of the game's variables.
#pragma once

#include "game/memory.hpp"
#include "game/structs.hpp"

#include <optional>

namespace game {

namespace address {
inline constexpr Address drawn_entities{0x7560DC};
inline constexpr Address local_views{0x6E4AB4};
inline constexpr Address connections{0x851CD8};
inline constexpr Address input_states{0x851FFC};
inline constexpr Address level{0x10E6128};
inline constexpr Address entities{0x10EEAD8};
inline constexpr Address head_bone{0x1693388};
inline constexpr Address draw_hud{0x830D2C};
inline constexpr Address screen_width{0x874ED0};
inline constexpr Address screen_height{0x874ED4};
inline constexpr Address white_material{0x874EFC};
inline constexpr std::array fonts{Address{0x1D9E000}, Address{0x1D9DFF0}, Address{0x1D9DFE8}, Address{0x874EC0}};
} // namespace address

inline Level& level() { return at<Level>(address::level); }
inline Entity& entity(int number) { return at<Entity>(address::entities, number); }
inline DrawnEntity& drawn_entity(int number) { return at<DrawnEntity>(address::drawn_entities, number); }
inline PlayerState& player_state(int local_player) { return at<LocalView>(address::local_views, local_player).player; }
inline Camera& camera(int local_player) { return at<LocalView>(address::local_views, local_player).camera; }
inline InputState& input_state(int local_player) { return at<InputState>(address::input_states, local_player); }

// Is this player in a match that runs on this console?
bool in_match(int local_player);

// Number of the player among all players of the match. Player 1 of the host has number 0.
std::optional<int> player_number(int local_player);

bool is_vehicle(const Entity& entity);
bool is_living_enemy_of(const Entity& player, const Entity& entity);

// Did the game's own line of sight check reach this entity?
bool is_visible_to(int player_number, const Entity& entity);

// Where the entity is drawn right now. Empty if it isn't drawn.
std::optional<Vec3> drawn_position(int entity_number);

// Where the head of a soldier is drawn right now.
std::optional<Vec3> drawn_head(int entity_number, int local_player);

} // namespace game
