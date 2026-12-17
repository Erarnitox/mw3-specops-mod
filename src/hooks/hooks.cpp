//----------------------------------------
// File:      hooks.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "hooks/hook.hpp"

#include "config.hpp"
#include "features/damage.hpp"
#include "features/script_edits.hpp"
#include "mod.hpp"

//----------------------------------------
// The functions behind the hooks. They only translate: registers of the game in, a call of the mod out.
// Which register contains what comes from the disassembly around each address.
//----------------------------------------
namespace handlers {
  //----------------------------------------
  // In the function for every hit on anything. The result 0 in r3 means that nothing happened.
  //----------------------------------------
  static Next on_damage(Registers& game) {
    const auto& victim = game.object<game::Entity>(31);
    const int damage = game.integer(22);
    if (not ignores_damage(victim, damage, the_mod().settings())) return Next::original_instruction;

    game.r[3] = 0;
    return jump_to(game::address_of("end_of_damage"));
  }

  //----------------------------------------
  // For every player and every command that they send
  //----------------------------------------
  static Next on_player_think(Registers& game) {
    the_mod().on_player_think(game.object<game::Entity>(31), game.object<game::Client>(25),
                              game.object<game::UserCommand>(30));
    return Next::original_instruction;
  }

  //----------------------------------------
  // After a compiled script was unpacked
  //----------------------------------------
  static Next on_script_loaded(Registers& game) {
    edit_script(game.object<game::Script>(31));
    return Next::original_instruction;
  }

  //----------------------------------------
  // Before the game draws the names of players
  //----------------------------------------
  static Next on_draw_below_hud(Registers& game) {
    the_mod().on_draw_below_hud(game.integer(3));
    return Next::original_instruction;
  }

  //----------------------------------------
  // After the game has drawn its display
  //----------------------------------------
  static Next on_draw_above_hud(Registers& game) {
    the_mod().on_draw_above_hud(game.integer(31));
    return Next::original_instruction;
  }

  //----------------------------------------
  // At the end of every frame
  //----------------------------------------
  static Next on_frame_end(Registers&) {
    the_mod().on_frame_end();
    return Next::original_instruction;
  }

  //----------------------------------------
  // Before a command of a local player is finished
  //----------------------------------------
  static Next on_input(Registers& game) {
    the_mod().on_input(game.integer(3), game.object<game::UserCommand>(4));
    return Next::original_instruction;
  }

  //----------------------------------------
  // First instruction of the function for button events
  //----------------------------------------
  static Next on_button(Registers& game) {
    const bool used_by_menu = the_mod().on_button(game.integer(3), game.integer(4));
    return used_by_menu ? return_to_caller(game) : Next::original_instruction;
  }

  //----------------------------------------
  // First instruction of the function that takes ammo out of the clip
  //----------------------------------------
  static Next on_take_ammo(Registers& game) {
    return the_mod().settings().unlimited_ammo ? return_to_caller(game) : Next::original_instruction;
  }

  //----------------------------------------
  // The game compares r3 with 0: does the player have the perk for rapid fire?
  //----------------------------------------
  static Next on_check_fire_perk(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[3] = 1;
    return Next::original_instruction;
  }

  //----------------------------------------
  // f1 is the part of the normal delay that is left with this perk
  //----------------------------------------
  static Next on_fire_delay(Registers& game) {
    if (the_mod().settings().rapid_fire) game.f[1] = config::rapid_fire_delay;
    return Next::original_instruction;
  }

  //----------------------------------------
  // r4 counts the shots since the trigger was pulled. After the first one, some weapons stop.
  //----------------------------------------
  static Next on_count_shot(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[4] = 0;
    return Next::original_instruction;
  }

  //----------------------------------------
  // r3 is the number of shots in a burst. From 2 on, the weapon takes a break after them.
  //----------------------------------------
  static Next on_check_burst(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[3] = 0;
    return Next::original_instruction;
  }

  //----------------------------------------
  // The game is about to multiply the recoil by f30
  //----------------------------------------
  static Next on_recoil(Registers& game) {
    if (the_mod().settings().no_recoil) game.f[30] = 0.0;
    return Next::original_instruction;
  }
} // namespace handlers

//----------------------------------------
// Connects a place in the game with a handler
//----------------------------------------
template <Handler handler>
static consteval Patch hook(const char* place, const char* reason) {
  return {static_cast<std::uint32_t>(game::address_of(place)),
          PatchKind::hook,
          {.code = hook_entry<handler>},
          patch_reason(reason)};
}

//----------------------------------------
// All places where the game calls us: the name in offsets.hpp, and what the hook is for
//----------------------------------------
[[gnu::section(".patches"), gnu::used]] static constexpr Patch hooks[]{
  hook<handlers::on_damage>("on_damage", "god mode, sentries can't be destroyed"),
  hook<handlers::on_player_think>("on_player_think", "L3 + R3: god mode, kill"),
  hook<handlers::on_script_loaded>("on_script_loaded", "sentry limit, credits"),
  hook<handlers::on_draw_below_hud>("on_draw_below_hud", "enemy overlay"),
  hook<handlers::on_draw_above_hud>("on_draw_above_hud", "status panel, menu"),
  hook<handlers::on_frame_end>("on_frame_end", "watermark"),
  hook<handlers::on_input>("on_input", "enemy list, aimbot"),
  hook<handlers::on_button>("on_button", "menu buttons"),
  hook<handlers::on_take_ammo>("on_take_ammo", "unlimited ammo"),
  hook<handlers::on_check_fire_perk>("on_check_fire_perk", "rapid fire: time between shots"),
  hook<handlers::on_fire_delay>("on_fire_delay", "rapid fire: time between shots"),
  hook<handlers::on_count_shot>("on_count_shot", "rapid fire: full auto"),
  hook<handlers::on_check_burst>("on_check_burst", "rapid fire: no pause after a burst"),
  hook<handlers::on_recoil>("on_recoil", "no recoil"),
};
