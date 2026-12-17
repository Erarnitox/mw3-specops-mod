// Functions of the game that we call. Their addresses are in functions.S.
#pragma once

#include "game/structs.hpp"

#include <cstdint>

extern "C" {

void game_draw_rect(float x, float y, float width, float height, float s0, float t0, float s1, float t1,
                    const float* color, const game::Material* material);
void game_draw_quad(const float* corners, const float* color, const game::Material* material);
void game_draw_text(const char* text, std::int32_t max_length, const game::Font* font, float x, float y, float scale_x,
                    float scale_y, float rotation, const float* color, std::int32_t style);
std::int32_t game_text_width(const char* text, std::int32_t max_length, const game::Font* font);
game::Viewport* game_viewport(std::int32_t local_player);

void* game_skeleton(std::int32_t entity_number, std::int32_t local_player);
std::int32_t game_bone_position(const game::DrawnEntity* entity, void* skeleton, std::int32_t bone, Vec3* result);

std::int32_t game_milliseconds();
void game_send_command(std::int32_t player_number, const char* command);
void game_damage(game::Entity* target, game::Entity* inflictor, game::Entity* attacker, const Vec3* direction,
                 const Vec3* point, std::int32_t damage, std::int32_t flags, std::int32_t cause, std::uint64_t arg9,
                 std::uint64_t arg10, std::uint64_t arg11, std::uint64_t arg12, std::uint64_t arg13);

} // extern "C"
