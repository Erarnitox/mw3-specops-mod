#include "features/aimbot.hpp"

#include "game/world.hpp"

#include <cstddef>
#include <optional>

namespace {

struct Angles { // in degrees
    float pitch, yaw;

    float size() const { return square_root(pitch * pitch + yaw * yaw); }
};

float degrees(AimRange range) {
    constexpr std::array<float, choice_names::aim_range.size()> limits{8.F, 20.F, 45.F, 180.F};
    return limits[static_cast<std::size_t>(range)];
}

// Share of the way to the target in one step.
float step(AimSpeed speed) {
    constexpr std::array<float, choice_names::aim_speed.size()> steps{.15F, .40F, 1.F};
    return steps[static_cast<std::size_t>(speed)];
}

Vec3 point_to_aim_at(const Enemy& enemy, Vec3 origin, AimTarget target) {
    if (!enemy.has_head) return origin + Vec3{0.F, 0.F, enemy.entity().box_center.z};
    const Vec3 head = enemy.head_offset;
    if (target == AimTarget::head) return origin + head + Vec3{0.F, 0.F, 2.F};
    return origin + Vec3{head.x * .5F, head.y * .5F, head.z * .72F};
}

// How far the view has to turn to look at the enemy. Empty if the enemy can't be a target.
std::optional<Angles> turn_to(const Enemy& enemy, int local_player, int player_number, AimTarget target) {
    const game::Entity& entity = enemy.entity();
    if (!game::is_visible_to(player_number, entity)) return std::nullopt;
    if (!game::is_living_enemy_of(game::entity(player_number), entity) || enemy.health() <= 0) return std::nullopt;
    const auto origin = game::drawn_position(enemy.number);
    if (!origin) return std::nullopt;

    const Vec3 way = point_to_aim_at(enemy, *origin, target) - game::camera(local_player).position;
    const float ground_distance = square_root(way.x * way.x + way.y * way.y);
    if (!(ground_distance > 1.F)) return std::nullopt;

    const game::PlayerState& player = game::player_state(local_player);
    const game::InputState& input = game::input_state(local_player);
    return Angles{wrap_degrees(-atan2_degrees(way.z, ground_distance) - player.base_pitch - input.pitch),
                  wrap_degrees(atan2_degrees(way.y, way.x) - player.base_yaw - input.yaw)};
}

void turn_view(int local_player, Angles turn) {
    const float base_pitch = game::player_state(local_player).base_pitch;
    game::InputState& input = game::input_state(local_player);
    const float pitch = clamp(wrap_degrees(input.pitch + turn.pitch + base_pitch), -85.F, 85.F);
    input.pitch = wrap_degrees(pitch - base_pitch);
    input.yaw = wrap_degrees(input.yaw + turn.yaw);
}

} // namespace

void Aimbot::update(int local_player, bool aiming, const Settings& settings, const EnemyList& enemies,
                    game::UserCommand& command) {
    const int last_target = targets_[local_player];
    forget_target(local_player);

    if (settings.aimbot == AimMode::off || (settings.aimbot == AimMode::while_aiming && !aiming)) return;
    const auto player_number = game::player_number(local_player);
    const game::PlayerState& player = game::player_state(local_player);
    const game::InputState& input = game::input_state(local_player);
    if (!player_number || player.is_dead()) return;
    if (!is_sane(player.base_pitch) || !is_sane(player.base_yaw) || !is_sane(input.pitch) || !is_sane(input.yaw))
        return;

    float best = degrees(settings.aim_range);
    Angles turn{};
    for (const Enemy& enemy : enemies.all()) {
        const auto candidate = turn_to(enemy, local_player, *player_number, settings.aim_target);
        if (!candidate) continue;
        const bool is_last_target = enemy.number == last_target;
        const float distance = candidate->size() * (is_last_target ? .6F : 1.F); // prefer to stay on the same enemy
        if (distance < best) {
            best = distance;
            turn = *candidate;
            targets_[local_player] = enemy.number;
        }
    }
    if (targets_[local_player] == nobody) return;

    const float share = step(settings.aim_speed);
    turn_view(local_player, {turn.pitch * share, turn.yaw * share});
    const bool on_target = absolute(turn.pitch) < 1.5F && absolute(turn.yaw) < 1.5F;
    if (settings.auto_fire && on_target) command.buttons |= game::UserCommand::fire;
}
