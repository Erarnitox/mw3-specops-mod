#include "game/world.hpp"

#include "game/functions.hpp"

#include <cstdint>

namespace game {

namespace {

// The numbers are the game's own: 1 fights against 2 and 3, 2 against 1 and 3, 3 against 1 and 2.
constexpr int team_count = 6;
constexpr std::array<std::uint8_t, team_count> enemies_of_team{0, 0b1100, 0b1010, 0b0110, 0, 0};

int team_of(const Entity& entity) {
    int team = 0;
    if (entity.sentient) {
        team = entity.sentient->team;
    } else if (entity.vehicle) {
        team = entity.vehicle_team;
    }
    return team >= 0 && team < team_count ? team : 0;
}

} // namespace

bool in_match(int local_player) {
    return local_player >= 0 && local_player < max_local_players &&
           at<Connection>(address::connections, local_player).state == Connection::in_match &&
           level().entities.get() == &entity(0);
}

std::optional<int> player_number(int local_player) {
    const int number = player_state(local_player).player_number;
    if (number < 0 || number >= max_players) return std::nullopt;
    return number;
}

bool is_vehicle(const Entity& entity) { return !entity.sentient && entity.vehicle; }

bool is_living_enemy_of(const Entity& player, const Entity& entity) {
    if (!entity.in_use || entity.health <= 0) return false;
    if (entity.type != Entity::type_soldier && !entity.vehicle) return false;
    return (enemies_of_team[team_of(player)] >> team_of(entity)) & 1;
}

bool is_visible_to(int player_number, const Entity& entity) {
    constexpr std::uint32_t visible_to_player_0 = 0x80000; // set by the game at 0x12FA8
    return (entity.flags & (visible_to_player_0 << player_number)) != 0;
}

std::optional<Vec3> drawn_position(int entity_number) {
    const DrawnEntity& drawn = drawn_entity(entity_number);
    const Entity& real = entity(entity_number);
    if (drawn.number != entity_number || drawn.type != real.type) return std::nullopt;
    if (!within(drawn.origin - real.origin, 400.F)) return std::nullopt; // left over from another entity
    return drawn.origin;
}

std::optional<Vec3> drawn_head(int entity_number, int local_player) {
    Vec3 head{};
    void* skeleton = game_skeleton(entity_number, local_player);
    if (!skeleton) return std::nullopt;
    if (!game_bone_position(&drawn_entity(entity_number), skeleton, at<std::uint16_t>(address::head_bone), &head))
        return std::nullopt;
    return head;
}

} // namespace game
