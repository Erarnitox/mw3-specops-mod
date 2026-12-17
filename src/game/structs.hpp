// The game's own data structures, as far as we know them. The static_asserts check every offset.
#pragma once

#include "game/memory.hpp"
#include "support/math.hpp"

#include <cstddef>
#include <cstdint>

namespace game {

inline constexpr int max_players = 4;       // in Spec Ops
inline constexpr int max_local_players = 2; // split screen

struct Material;

struct Sentient { // anything that fights: players and soldiers
    Unknown<4> unknown_0;
    std::int32_t team;
};
static_assert(offsetof(Sentient, team) == 0x4);

struct Client { // a player, as the game logic sees them
    Unknown<0x104> unknown_0;
    std::int32_t number;
    Unknown<0xAF02 - 0x108> unknown_108;
    std::uint8_t unknown_af02; // the script function kill() clears this first
};
static_assert(offsetof(Client, number) == 0x104);
static_assert(offsetof(Client, unknown_af02) == 0xAF02);

struct Vehicle;
struct Turret;

struct Entity { // everything that exists in the level
    static constexpr std::uint8_t type_soldier = 0xD;
    static constexpr std::uint16_t nobody = 0x7FF;

    std::uint8_t type;
    Unknown<0x77> unknown_1;
    std::int32_t vehicle_team;
    Unknown<0xA> unknown_7c;
    std::uint16_t owner; // of a sentry: entity number of the player, or nobody
    Unknown<0x2C> unknown_88;
    std::uint8_t in_use;
    Unknown<0x3> unknown_b5;
    Vec3 box_center; // relative to the origin
    Vec3 box_half_size;
    Unknown<0x1C> unknown_d0;
    Vec3 origin;
    Unknown<0x14> unknown_f8;
    Pointer<Client> client;
    Unknown<0x4> unknown_110;
    Pointer<Sentient> sentient;
    Pointer<Vehicle> vehicle;
    Pointer<Turret> turret;
    Unknown<0x5> unknown_120;
    std::uint8_t takes_damage;
    Unknown<0x16> unknown_126;
    std::uint32_t flags;
    Unknown<0x10> unknown_140;
    std::int32_t health;
    std::int32_t max_health; // not reliable, see EnemyList
    Unknown<0x118> unknown_158;
};
static_assert(offsetof(Entity, vehicle_team) == 0x78);
static_assert(offsetof(Entity, owner) == 0x86);
static_assert(offsetof(Entity, in_use) == 0xB4);
static_assert(offsetof(Entity, box_center) == 0xB8);
static_assert(offsetof(Entity, origin) == 0xEC);
static_assert(offsetof(Entity, client) == 0x10C);
static_assert(offsetof(Entity, sentient) == 0x114);
static_assert(offsetof(Entity, vehicle) == 0x118);
static_assert(offsetof(Entity, turret) == 0x11C);
static_assert(offsetof(Entity, takes_damage) == 0x125);
static_assert(offsetof(Entity, flags) == 0x13C);
static_assert(offsetof(Entity, health) == 0x150);
static_assert(offsetof(Entity, max_health) == 0x154);
static_assert(sizeof(Entity) == 0x270);

struct DrawnEntity { // the same entity, as it is drawn right now
    Unknown<0x10> unknown_0;
    Vec3 origin;
    Unknown<0xA4> unknown_1c;
    std::uint8_t type;
    Unknown<0x83> unknown_c1;
    std::uint16_t number;
    Unknown<0x42> unknown_146;
};
static_assert(offsetof(DrawnEntity, origin) == 0x10);
static_assert(offsetof(DrawnEntity, type) == 0xC0);
static_assert(offsetof(DrawnEntity, number) == 0x144);
static_assert(sizeof(DrawnEntity) == 0x188);

struct PlayerState {
    static constexpr std::int32_t first_dead_state = 6;

    Unknown<0x4> unknown_0;
    std::int32_t state;
    Unknown<0x58> unknown_8;
    float base_pitch; // the real view angle is this plus the one in InputState
    float base_yaw;
    Unknown<0x9C> unknown_68;
    std::int32_t player_number;
    Unknown<0x58> unknown_108;
    std::int32_t health;
    Unknown<0x4> unknown_164;
    std::int32_t max_health;

    bool is_dead() const { return state >= first_dead_state; }
};
static_assert(offsetof(PlayerState, state) == 0x4);
static_assert(offsetof(PlayerState, base_pitch) == 0x60);
static_assert(offsetof(PlayerState, player_number) == 0x104);
static_assert(offsetof(PlayerState, health) == 0x160);
static_assert(offsetof(PlayerState, max_health) == 0x168);

struct Camera {
    Unknown<0x10> unknown_0;
    float tan_half_fov_x;
    float tan_half_fov_y;
    Vec3 position;
    Vec3 forward;
    Vec3 left;
    Vec3 up;
};
static_assert(offsetof(Camera, position) == 0x18);
static_assert(offsetof(Camera, up) == 0x3C);

struct LocalView { // what a player in front of this console sees
    Unknown<0x15AF0> unknown_0;
    PlayerState player;
    Unknown<0x208B0 - 0x15AF0 - sizeof(PlayerState)> unknown_15c5c;
    Camera camera;
    Unknown<0x38890 - 0x208B0 - sizeof(Camera)> unknown_208f8;
};
static_assert(offsetof(LocalView, player) == 0x15AF0);
static_assert(offsetof(LocalView, camera) == 0x208B0);
static_assert(sizeof(LocalView) == 0x38890);

struct InputState {
    Unknown<0x58> unknown_0;
    float pitch;
    float yaw;
    Unknown<0xBE50 - 0x60> unknown_60;
};
static_assert(offsetof(InputState, pitch) == 0x58);
static_assert(sizeof(InputState) == 0xBE50);

struct Connection {
    static constexpr std::int32_t in_match = 6;

    std::int32_t state;
    Unknown<0x194> unknown_4;
};
static_assert(sizeof(Connection) == 0x198);

struct Level {
    Unknown<0x4> unknown_0;
    Pointer<Entity> entities;
    std::int32_t entity_count;
    Unknown<0x28> unknown_c;
    std::int32_t time; // in milliseconds
};
static_assert(offsetof(Level, entities) == 0x4);
static_assert(offsetof(Level, time) == 0x34);

struct UserCommand { // the buttons of one player for one moment
    static constexpr std::uint32_t fire = 0x1;
    static constexpr std::uint32_t melee = 0x4;     // R3
    static constexpr std::uint32_t sprint = 0x2000; // L3
    static constexpr std::uint32_t aim = 0x80800;   // L1

    Unknown<0x4> unknown_0;
    std::uint32_t buttons;

    bool any_pressed(std::uint32_t mask) const { return (buttons & mask) != 0; }
    bool all_pressed(std::uint32_t mask) const { return (buttons & mask) == mask; }
};
static_assert(offsetof(UserCommand, buttons) == 0x4);

struct Script { // a compiled script file, right after it was loaded
    Unknown<0xC> unknown_0;
    std::uint32_t size;
    Unknown<0x4> unknown_10;
    Pointer<std::uint8_t> code;
};
static_assert(offsetof(Script, size) == 0xC);
static_assert(offsetof(Script, code) == 0x14);

struct Font {
    Unknown<0x4> unknown_0;
    std::int32_t line_height;
};

struct Viewport { // the part of the screen that belongs to one player
    Unknown<0x20> unknown_0;
    float width;
    float height;
};
static_assert(offsetof(Viewport, width) == 0x20);

struct BoolDvar { // a setting of the game ("dvar")
    Unknown<0x8> unknown_0;
    bool value;
};
static_assert(offsetof(BoolDvar, value) == 0x8);

} // namespace game
