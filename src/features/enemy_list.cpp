//----------------------------------------
// File:      enemy_list.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "features/enemy_list.hpp"

#include "game/world.hpp"

//----------------------------------------
// The scripts give helicopters this much extra health and treat them as shot down when it is all that's left
//----------------------------------------
static constexpr int helicopter_extra_health = 20000;

//----------------------------------------
// Other kinds have none
//----------------------------------------
static constexpr int extra_health(EnemyKind kind) {
  return kind == EnemyKind::helicopter ? helicopter_extra_health : 0;
}

//----------------------------------------
// Helicopters can have less health while they crash, so they stay helicopters
//----------------------------------------
static EnemyKind kind_of(const game::Entity& entity, const Enemy* before) {
  if (not game::is_vehicle(entity)) return EnemyKind::soldier;
  const bool was_helicopter = before && before->kind == EnemyKind::helicopter;
  return was_helicopter || entity.health > helicopter_extra_health ? EnemyKind::helicopter : EnemyKind::vehicle;
}

//----------------------------------------
// The scripts need a moment to set the final health of a new enemy. It can go down while they do.
//----------------------------------------
static constexpr int spawn_time = 1000;

//----------------------------------------
// The game's own max_health is useless: whenever a script writes the health of an enemy, the game sets max_health to
// the same value (at 0x175594), and juggernaut scripts do that after every hit. So we remember the highest value that
// we have seen.
//----------------------------------------
static void track_health(Enemy& enemy, const Enemy* before, int now) {
  const game::Entity& entity = enemy.entity();
  enemy.first_seen = before ? before->first_seen : now;
  enemy.full_health = before ? before->full_health : entity.max_health - extra_health(enemy.kind);

  const bool still_spawning = now - enemy.first_seen < spawn_time && entity.health == entity.max_health;
  if (enemy.health() > enemy.full_health || still_spawning) enemy.full_health = enemy.health();
}

//----------------------------------------
// The aimbot and the overlay need the position of the head
//----------------------------------------
static void find_head(Enemy& enemy, int local_player) {
  enemy.has_head = false;
  if (enemy.is_vehicle()) return;
  const auto origin = game::drawn_position(enemy.number);
  if (not origin) return;
  const auto head = game::drawn_head(enemy.number, local_player);
  if (not head) return;
  enemy.head_offset = *head - *origin;
  enemy.has_head = within(enemy.head_offset, 200.0f);
}

//----------------------------------------
// The number is enough to find it
//----------------------------------------
const game::Entity& Enemy::entity() const {
  return game::entity(number);
}

//----------------------------------------
// Without the part that the scripts add
//----------------------------------------
int Enemy::health() const {
  return entity().health - extra_health(kind);
}

//----------------------------------------
// Enemies that were in the list before keep their data. Both lists are sorted by number.
//----------------------------------------
void EnemyList::update(int local_player) {
  const auto old_enemies = enemies_;
  const std::size_t old_count = count_;
  count_ = 0;

  const auto player = game::player_number(local_player);
  if (not player) return;

  const int now = game::level().time;
  const int entity_count = game::level().entity_count;
  const int last = entity_count < 0 || entity_count > 2046 ? 2046 : entity_count;
  std::size_t old = 0;
  for (int number = game::max_players; number < last && count_ < enemies_.size(); ++number) {
    const game::Entity& entity = game::entity(number);
    if (not game::is_living_enemy_of(game::entity(*player), entity)) continue;

    while (old < old_count && old_enemies[old].number < number) ++old;
    const bool known = old < old_count && old_enemies[old].number == number &&
                       old_enemies[old].first_seen <= now; // the time goes back when a level restarts
    const Enemy* before = known ? &old_enemies[old] : nullptr;

    Enemy& enemy = enemies_[count_++];
    enemy.number = static_cast<std::int16_t>(number);
    enemy.kind = kind_of(entity, before);
    track_health(enemy, before, now);
    find_head(enemy, local_player);
  }
}

//----------------------------------------
// Asks the game again
//----------------------------------------
int EnemyList::count_alive() const {
  int alive = 0;
  for (const Enemy& enemy : all()) alive += enemy.health() > 0;
  return alive;
}
