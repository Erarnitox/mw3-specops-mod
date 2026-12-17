// Finds all living enemies, once per moment of input. The overlay, the aimbot and the status panel use the result.
#pragma once

#include "game/structs.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

enum class EnemyKind : std::uint8_t { soldier, vehicle, helicopter };

struct Enemy {
    std::int16_t number; // of the entity
    EnemyKind kind;
    bool has_head;    // false for vehicles and for soldiers that aren't drawn
    Vec3 head_offset; // from the origin, only if has_head
    int full_health;
    int first_seen; // level time in milliseconds

    const game::Entity& entity() const;
    int health() const; // 0 or less: dead, or a helicopter that is crashing
    bool is_vehicle() const { return kind != EnemyKind::soldier; }
};
static_assert(sizeof(Enemy) == 24, "there is little memory for variables, see mod.ld");

class EnemyList {
public:
    void update(int local_player);
    void clear() { count_ = 0; }

    std::span<const Enemy> all() const { return {enemies_.data(), count_}; }
    int count_alive() const;

private:
    std::array<Enemy, 40> enemies_{};
    std::size_t count_ = 0;
};
