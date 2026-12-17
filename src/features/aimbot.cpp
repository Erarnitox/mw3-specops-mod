//----------------------------------------
// File:      aimbot.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/aimbot.hpp"

#include "game/world.hpp"

#include <cstddef>
#include <optional>

//----------------------------------------
// A turn of the view in degrees
//----------------------------------------
struct Angles {
  float pitch, yaw;

  //----------------------------------------
  // How far the view has to turn, no matter in which direction
  //----------------------------------------
  float size() const {
    return square_root(pitch * pitch + yaw * yaw);
  }
};

//----------------------------------------
// The largest turn that the aimbot makes
//----------------------------------------
static float degrees(AimRange range) {
  constexpr std::array<float, choice_names::aim_range.size()> limits{8.0f, 20.0f, 45.0f, 180.0f};
  return limits[static_cast<std::size_t>(range)];
}

//----------------------------------------
// Share of the way to the target in one step
//----------------------------------------
static float step(AimSpeed speed) {
  constexpr std::array<float, choice_names::aim_speed.size()> steps{0.15f, 0.40f, 1.0f};
  return steps[static_cast<std::size_t>(speed)];
}

//----------------------------------------
// The head is a little above its bone. Enemies without a known head get a point in their middle.
//----------------------------------------
static Vec3 point_to_aim_at(const Enemy& enemy, Vec3 origin, AimTarget target) {
  if (not enemy.has_head) return origin + Vec3{0.0f, 0.0f, enemy.entity().box_center.z};
  const Vec3 head = enemy.head_offset;
  if (target == AimTarget::head) return origin + head + Vec3{0.0f, 0.0f, 2.0f};
  return origin + Vec3{head.x * 0.5f, head.y * 0.5f, head.z * 0.72f};
}

//----------------------------------------
// How far the view has to turn to look at the enemy. Empty if the enemy can't be a target.
//----------------------------------------
static std::optional<Angles> turn_to(const Enemy& enemy, int local_player, int player_number, AimTarget target) {
  const game::Entity& entity = enemy.entity();
  if (not game::is_visible_to(player_number, entity)) return std::nullopt;
  if (not game::is_living_enemy_of(game::entity(player_number), entity) || enemy.health() <= 0) return std::nullopt;
  const auto origin = game::drawn_position(enemy.number);
  if (not origin) return std::nullopt;

  const Vec3 way = point_to_aim_at(enemy, *origin, target) - game::camera(local_player).position;
  const float ground_distance = square_root(way.x * way.x + way.y * way.y);
  if (not (ground_distance > 1.0f)) return std::nullopt;

  const game::PlayerState& player = game::player_state(local_player);
  const game::InputState& input = game::input_state(local_player);
  return Angles{wrap_degrees(-atan2_degrees(way.z, ground_distance) - player.base_pitch - input.pitch),
                wrap_degrees(atan2_degrees(way.y, way.x) - player.base_yaw - input.yaw)};
}

//----------------------------------------
// The game doesn't allow to look straight up or down
//----------------------------------------
static void turn_view(int local_player, Angles turn) {
  const float base_pitch = game::player_state(local_player).base_pitch;
  game::InputState& input = game::input_state(local_player);
  const float pitch = clamp(wrap_degrees(input.pitch + turn.pitch + base_pitch), -85.0f, 85.0f);
  input.pitch = wrap_degrees(pitch - base_pitch);
  input.yaw = wrap_degrees(input.yaw + turn.yaw);
}

//----------------------------------------
// Chooses a target and turns the view a part of the way
//----------------------------------------
void Aimbot::update(int local_player, bool aiming, const Settings& settings, const EnemyList& enemies,
                    game::UserCommand& command) {
  const int last_target = targets_[local_player];
  forget_target(local_player);

  if (settings.aimbot == AimMode::off || (settings.aimbot == AimMode::while_aiming && not aiming)) return;
  const auto player_number = game::player_number(local_player);
  const game::PlayerState& player = game::player_state(local_player);
  const game::InputState& input = game::input_state(local_player);
  if (not player_number || player.is_dead()) return;
  if (not is_sane(player.base_pitch) || not is_sane(player.base_yaw) || not is_sane(input.pitch) ||
      not is_sane(input.yaw))
    return;

  float best = degrees(settings.aim_range);
  Angles turn{};
  for (const Enemy& enemy : enemies.all()) {
    const auto candidate = turn_to(enemy, local_player, *player_number, settings.aim_target);
    if (not candidate) continue;
    const bool is_last_target = enemy.number == last_target;
    const float distance = candidate->size() * (is_last_target ? 0.6f : 1.0f); // prefer to stay on the same enemy
    if (distance < best) {
      best = distance;
      turn = *candidate;
      targets_[local_player] = enemy.number;
    }
  }
  if (targets_[local_player] == nobody) return;

  const float share = step(settings.aim_speed);
  turn_view(local_player, {turn.pitch * share, turn.yaw * share});
  const bool on_target = absolute(turn.pitch) < 1.5f && absolute(turn.yaw) < 1.5f;
  if (settings.auto_fire && on_target) command.buttons |= game::UserCommand::fire;
}
