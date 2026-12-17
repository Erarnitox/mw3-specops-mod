//----------------------------------------
// File:      functions.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/function.hpp"
#include "game/structs.hpp"

#include <cstdint>

//----------------------------------------
// The functions of the game that we call. Their addresses are in offsets.hpp
//----------------------------------------
namespace game {
  //----------------------------------------
  // A rectangle with a part of a picture. Positions and sizes are in pixels, the color has 4 numbers.
  //----------------------------------------
  inline constexpr Function<address_of("draw_rect"),
                            void(float x, float y, float width, float height, float s0, float t0, float s1, float t1,
                                 const float* color, const Material* material)>
    draw_rect;

  //----------------------------------------
  // Any area with four corners
  //----------------------------------------
  inline constexpr Function<address_of("draw_quad"),
                            void(const float* corners, const float* color, const Material* material)>
    draw_quad;

  //----------------------------------------
  // A text. `y` is the line on which the letters stand
  //----------------------------------------
  inline constexpr Function<address_of("draw_text"),
                            void(const char* text, std::int32_t max_length, const Font* font, float x, float y,
                                 float scale_x, float scale_y, float rotation, const float* color, std::int32_t style)>
    draw_text;

  //----------------------------------------
  // How wide a text will be
  //----------------------------------------
  inline constexpr Function<address_of("text_width"),
                            std::int32_t(const char* text, std::int32_t max_length, const Font* font)>
    text_width;

  //----------------------------------------
  // The part of the screen that belongs to a local player
  //----------------------------------------
  inline constexpr Function<address_of("viewport"), Viewport*(std::int32_t local_player)> viewport;

  //----------------------------------------
  // What a soldier looks like right now. Can be missing.
  //----------------------------------------
  inline constexpr Function<address_of("skeleton"), void*(std::int32_t entity_number, std::int32_t local_player)>
    skeleton;

  //----------------------------------------
  // The position of one bone. The result is 0 if there is no such bone.
  //----------------------------------------
  inline constexpr Function<address_of("bone_position"),
                            std::int32_t(const DrawnEntity* entity, void* skeleton, std::int32_t bone, Vec3* result)>
    bone_position;

  //----------------------------------------
  // Time since the start of the game
  //----------------------------------------
  inline constexpr Function<address_of("milliseconds"), std::int32_t()> milliseconds;

  //----------------------------------------
  // Sends a command to the console of a player
  //----------------------------------------
  inline constexpr Function<address_of("send_command"), void(std::int32_t player_number, const char* command)>
    send_command;

  //----------------------------------------
  // Hurts an object, like a shot or an explosion
  //----------------------------------------
  inline constexpr Function<address_of("damage"),
                            void(Entity* target, Entity* inflictor, Entity* attacker, const Vec3* direction,
                                 const Vec3* point, std::int32_t damage, std::int32_t flags, std::int32_t cause,
                                 std::uint64_t argument_9, std::uint64_t argument_10, std::uint64_t argument_11,
                                 std::uint64_t argument_12, std::uint64_t argument_13)>
    damage;
} // namespace game
