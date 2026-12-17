#include "features/damage.hpp"

#include "game/functions.hpp"
#include "game/world.hpp"

namespace {

constexpr int deadly_damage = 0x3FFFFFFF; // the game's script function kill() uses the same number

bool belongs_to_player(const game::Entity& entity) {
    return entity.owner < game::Entity::nobody && game::entity(entity.owner).client;
}

} // namespace

bool ignores_damage(const game::Entity& victim, int damage, const Settings& settings) {
    if (!victim.client) return victim.turret && belongs_to_player(victim);
    if (damage == deadly_damage) return false;
    const int number = victim.client->number;
    return number < 0 || number >= game::max_players || settings.god_mode[number];
}

void kill_player(game::Entity& player, game::Client& client) {
    constexpr std::uint32_t god_mode_flags = 0x3;
    if (player.health <= 0) return;

    // The script function kill() prepares the player in the same way (0x179918).
    player.takes_damage = 1;
    client.unknown_af02 = 0;
    player.flags &= ~god_mode_flags;
    const Vec3 point = player.origin;
    game_damage(&player, nullptr, nullptr, nullptr, &point, deadly_damage, 0, 0, 0, 0, 0, 0, 0);
}
