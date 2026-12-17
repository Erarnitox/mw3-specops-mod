//----------------------------------------
// File:      structs.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/memory.hpp"
#include "support/math.hpp"

#include <cstddef>
#include <cstdint>

//----------------------------------------
// The game's own data structures, as far as we know them. Their offsets are in
// offsets.hpp, and the static_asserts check that every member is where it belongs.
//----------------------------------------
namespace game {
  inline constexpr int max_players = 4;       // in Spec Ops
  inline constexpr int max_local_players = 2; // split screen

  //----------------------------------------
  // Structures that we only pass on
  //----------------------------------------
  struct Material;
  struct Vehicle;
  struct Turret;

  //----------------------------------------
  // Anything that fights: players and soldiers
  //----------------------------------------
  struct Sentient {
    using Offset = offsets::Sentient;

    Gap<0, Offset::team> gap_0;
    std::int32_t team;
  };
  static_assert(offsetof(Sentient, team) == offsets::Sentient::team);

  //----------------------------------------
  // A player, as the game logic sees them
  //----------------------------------------
  struct Client {
    using Offset = offsets::Client;

    Gap<0, Offset::number> gap_0;
    std::int32_t number;
    Gap<Offset::number + 4, Offset::unknown_af02> gap_1;
    std::uint8_t unknown_af02;
  };
  static_assert(offsetof(Client, number) == offsets::Client::number);
  static_assert(offsetof(Client, unknown_af02) == offsets::Client::unknown_af02);

  //----------------------------------------
  // Everything that exists in the level
  //----------------------------------------
  struct Entity {
    using Offset = offsets::Entity;

    static constexpr std::uint8_t type_soldier = 0xD;
    static constexpr std::uint16_t nobody = 0x7FF;

    std::uint8_t type;
    Gap<Offset::type + 1, Offset::vehicle_team> gap_0;
    std::int32_t vehicle_team;
    Gap<Offset::vehicle_team + 4, Offset::owner> gap_1;
    std::uint16_t owner; // of a sentry: entity number of the player, or nobody
    Gap<Offset::owner + 2, Offset::in_use> gap_2;
    std::uint8_t in_use;
    Gap<Offset::in_use + 1, Offset::box_center> gap_3;
    Vec3 box_center; // relative to the origin
    Vec3 box_half_size;
    Gap<Offset::box_center + 24, Offset::origin> gap_4;
    Vec3 origin;
    Gap<Offset::origin + 12, Offset::client> gap_5;
    Pointer<Client> client;
    Gap<Offset::client + 4, Offset::sentient> gap_6;
    Pointer<Sentient> sentient;
    Pointer<Vehicle> vehicle;
    Pointer<Turret> turret;
    Gap<Offset::sentient + 12, Offset::takes_damage> gap_7;
    std::uint8_t takes_damage;
    Gap<Offset::takes_damage + 1, Offset::flags> gap_8;
    std::uint32_t flags;
    Gap<Offset::flags + 4, Offset::health> gap_9;
    std::int32_t health;
    std::int32_t max_health; // not reliable, see track_health() in enemy_list.cpp
    Gap<Offset::health + 8, Offset::size> gap_10;
  };
  static_assert(offsetof(Entity, type) == offsets::Entity::type);
  static_assert(offsetof(Entity, vehicle_team) == offsets::Entity::vehicle_team);
  static_assert(offsetof(Entity, owner) == offsets::Entity::owner);
  static_assert(offsetof(Entity, in_use) == offsets::Entity::in_use);
  static_assert(offsetof(Entity, box_center) == offsets::Entity::box_center);
  static_assert(offsetof(Entity, origin) == offsets::Entity::origin);
  static_assert(offsetof(Entity, client) == offsets::Entity::client);
  static_assert(offsetof(Entity, sentient) == offsets::Entity::sentient);
  static_assert(offsetof(Entity, takes_damage) == offsets::Entity::takes_damage);
  static_assert(offsetof(Entity, flags) == offsets::Entity::flags);
  static_assert(offsetof(Entity, health) == offsets::Entity::health);
  static_assert(sizeof(Entity) == offsets::Entity::size);

  //----------------------------------------
  // The same entity, as it is drawn right now
  //----------------------------------------
  struct DrawnEntity {
    using Offset = offsets::DrawnEntity;

    Gap<0, Offset::origin> gap_0;
    Vec3 origin;
    Gap<Offset::origin + 12, Offset::type> gap_1;
    std::uint8_t type;
    Gap<Offset::type + 1, Offset::number> gap_2;
    std::uint16_t number;
    Gap<Offset::number + 2, Offset::size> gap_3;
  };
  static_assert(offsetof(DrawnEntity, origin) == offsets::DrawnEntity::origin);
  static_assert(offsetof(DrawnEntity, type) == offsets::DrawnEntity::type);
  static_assert(offsetof(DrawnEntity, number) == offsets::DrawnEntity::number);
  static_assert(sizeof(DrawnEntity) == offsets::DrawnEntity::size);

  //----------------------------------------
  // What the console knows about a local player
  //----------------------------------------
  struct PlayerState {
    using Offset = offsets::PlayerState;

    static constexpr std::int32_t first_dead_state = 6;

    Gap<0, Offset::state> gap_0;
    std::int32_t state;
    Gap<Offset::state + 4, Offset::base_pitch> gap_1;
    float base_pitch; // the real view angle is this plus the one in InputState
    float base_yaw;
    Gap<Offset::base_pitch + 8, Offset::player_number> gap_2;
    std::int32_t player_number;
    Gap<Offset::player_number + 4, Offset::health> gap_3;
    std::int32_t health;
    Gap<Offset::health + 4, Offset::max_health> gap_4;
    std::int32_t max_health;

    //----------------------------------------
    // Dead players still have a state, for example while they watch others
    //----------------------------------------
    bool is_dead() const {
      return state >= first_dead_state;
    }
  };
  static_assert(offsetof(PlayerState, state) == offsets::PlayerState::state);
  static_assert(offsetof(PlayerState, base_pitch) == offsets::PlayerState::base_pitch);
  static_assert(offsetof(PlayerState, player_number) == offsets::PlayerState::player_number);
  static_assert(offsetof(PlayerState, health) == offsets::PlayerState::health);
  static_assert(offsetof(PlayerState, max_health) == offsets::PlayerState::max_health);

  //----------------------------------------
  // Position and direction of the view
  //----------------------------------------
  struct Camera {
    using Offset = offsets::Camera;

    Gap<0, Offset::tan_half_fov_x> gap_0;
    float tan_half_fov_x;
    float tan_half_fov_y;
    Vec3 position;
    Vec3 forward;
    Vec3 left;
    Vec3 up;
  };
  static_assert(offsetof(Camera, tan_half_fov_x) == offsets::Camera::tan_half_fov_x);

  //----------------------------------------
  // Everything that a player in front of this console sees
  //----------------------------------------
  struct LocalView {
    using Offset = offsets::LocalView;

    Gap<0, Offset::player> gap_0;
    PlayerState player;
    Gap<Offset::player + sizeof(PlayerState), Offset::camera> gap_1;
    Camera camera;
    Gap<Offset::camera + sizeof(Camera), Offset::size> gap_2;
  };
  static_assert(offsetof(LocalView, player) == offsets::LocalView::player);
  static_assert(offsetof(LocalView, camera) == offsets::LocalView::camera);
  static_assert(sizeof(LocalView) == offsets::LocalView::size);

  //----------------------------------------
  // The view angles that the player controls
  //----------------------------------------
  struct InputState {
    using Offset = offsets::InputState;

    Gap<0, Offset::pitch> gap_0;
    float pitch;
    float yaw;
    Gap<Offset::pitch + 8, Offset::size> gap_1;
  };
  static_assert(offsetof(InputState, pitch) == offsets::InputState::pitch);
  static_assert(sizeof(InputState) == offsets::InputState::size);

  //----------------------------------------
  // Connection of a local player to the match
  //----------------------------------------
  struct Connection {
    using Offset = offsets::Connection;

    static constexpr std::int32_t in_match = 6;

    std::int32_t state;
    Gap<Offset::state + 4, Offset::size> gap_0;
  };
  static_assert(offsetof(Connection, state) == offsets::Connection::state);
  static_assert(sizeof(Connection) == offsets::Connection::size);

  //----------------------------------------
  // The running level
  //----------------------------------------
  struct Level {
    using Offset = offsets::Level;

    Gap<0, Offset::entities> gap_0;
    Pointer<Entity> entities;
    std::int32_t entity_count;
    Gap<Offset::entities + 8, Offset::time> gap_1;
    std::int32_t time; // in milliseconds
  };
  static_assert(offsetof(Level, entities) == offsets::Level::entities);
  static_assert(offsetof(Level, time) == offsets::Level::time);

  //----------------------------------------
  // The buttons of one player for one moment
  //----------------------------------------
  struct UserCommand {
    using Offset = offsets::UserCommand;

    static constexpr std::uint32_t fire = 0x1;
    static constexpr std::uint32_t melee = 0x4;     // R3
    static constexpr std::uint32_t sprint = 0x2000; // L3
    static constexpr std::uint32_t aim = 0x80800;   // L1

    Gap<0, Offset::buttons> gap_0;
    std::uint32_t buttons;

    //----------------------------------------
    // Is at least one of these buttons pressed?
    //----------------------------------------
    bool any_pressed(std::uint32_t mask) const {
      return (buttons & mask) != 0;
    }

    //----------------------------------------
    // Are all of these buttons pressed?
    //----------------------------------------
    bool all_pressed(std::uint32_t mask) const {
      return (buttons & mask) == mask;
    }
  };
  static_assert(offsetof(UserCommand, buttons) == offsets::UserCommand::buttons);

  //----------------------------------------
  // A compiled script file, right after it was loaded
  //----------------------------------------
  struct Script {
    using Offset = offsets::Script;

    Gap<0, Offset::size_of_code> gap_0;
    std::uint32_t size_of_code;
    Gap<Offset::size_of_code + 4, Offset::code> gap_1;
    Pointer<std::uint8_t> code;
  };
  static_assert(offsetof(Script, size_of_code) == offsets::Script::size_of_code);
  static_assert(offsetof(Script, code) == offsets::Script::code);

  //----------------------------------------
  // A font of the game
  //----------------------------------------
  struct Font {
    using Offset = offsets::Font;

    Gap<0, Offset::line_height> gap_0;
    std::int32_t line_height;
  };
  static_assert(offsetof(Font, line_height) == offsets::Font::line_height);

  //----------------------------------------
  // Pointers to the loaded fonts. The order is the one that looks best in the menu.
  //----------------------------------------
  struct Fonts {
    using Offset = offsets::Fonts;

    Gap<0, Offset::third_choice> gap_0;
    Pointer<Font> third_choice;
    Gap<Offset::third_choice + 4, Offset::second_choice> gap_1;
    Pointer<Font> second_choice;
    Gap<Offset::second_choice + 4, Offset::first_choice> gap_2;
    Pointer<Font> first_choice;
  };
  static_assert(offsetof(Fonts, third_choice) == offsets::Fonts::third_choice);
  static_assert(offsetof(Fonts, second_choice) == offsets::Fonts::second_choice);
  static_assert(offsetof(Fonts, first_choice) == offsets::Fonts::first_choice);

  //----------------------------------------
  // The part of the screen that belongs to one player
  //----------------------------------------
  struct Viewport {
    using Offset = offsets::Viewport;

    Gap<0, Offset::width> gap_0;
    float width;
    float height;
  };
  static_assert(offsetof(Viewport, width) == offsets::Viewport::width);

  //----------------------------------------
  // The whole screen and what is needed to draw on it
  //----------------------------------------
  struct Screen {
    using Offset = offsets::Screen;

    Gap<0, Offset::default_font> gap_0;
    Pointer<Font> default_font;
    Gap<Offset::default_font + 4, Offset::width> gap_1;
    std::int32_t width;
    std::int32_t height;
    Gap<Offset::width + 8, Offset::white_material> gap_2;
    Pointer<Material> white_material; // for areas with a single color
  };
  static_assert(offsetof(Screen, default_font) == offsets::Screen::default_font);
  static_assert(offsetof(Screen, width) == offsets::Screen::width);
  static_assert(offsetof(Screen, white_material) == offsets::Screen::white_material);

  //----------------------------------------
  // Numbers of the bone names
  //----------------------------------------
  struct BoneNames {
    using Offset = offsets::BoneNames;

    Gap<0, Offset::head> gap_0;
    std::uint16_t head;
  };
  static_assert(offsetof(BoneNames, head) == offsets::BoneNames::head);

  //----------------------------------------
  // A setting of the game ("dvar")
  //----------------------------------------
  struct BoolDvar {
    using Offset = offsets::BoolDvar;

    Gap<0, Offset::value> gap_0;
    bool value;
  };
  static_assert(offsetof(BoolDvar, value) == offsets::BoolDvar::value);
} // namespace game
