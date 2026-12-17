// The functions behind the hooks in hooks.S. They only translate: registers of the game in, a call of the mod out.
// Which register contains what comes from the disassembly around each address.

#include "hooks/registers.hpp"

#include "config.hpp"
#include "features/damage.hpp"
#include "features/script_edits.hpp"
#include "mod.hpp"

extern "C" {

// 0x13FC58, in the function for every hit on anything
Next on_damage(Registers& game) {
    constexpr game::Address end_of_function{0x140698};
    const auto& victim = game.object<game::Entity>(31);
    const int damage = game.integer(22);
    if (!ignores_damage(victim, damage, the_mod().settings())) return Next::original_instruction;
    game.r[3] = 0; // result: nothing happened
    return jump_to(end_of_function);
}

// 0x12FF14, for every player and every command that they send
Next on_player_think(Registers& game) {
    the_mod().on_player_think(game.object<game::Entity>(31), game.object<game::Client>(25),
                              game.object<game::UserCommand>(30));
    return Next::original_instruction;
}

// 0x239A40, after a compiled script was unpacked
Next on_script_loaded(Registers& game) {
    edit_script(game.object<game::Script>(31));
    return Next::original_instruction;
}

// 0x22E20, before the game draws the names of players
Next on_draw_below_hud(Registers& game) {
    the_mod().on_draw_below_hud(game.integer(3));
    return Next::original_instruction;
}

// 0x22EFC, after the game has drawn its display
Next on_draw_above_hud(Registers& game) {
    the_mod().on_draw_above_hud(game.integer(31));
    return Next::original_instruction;
}

// 0x85748, at the end of every frame
Next on_frame_end(Registers&) {
    the_mod().on_frame_end();
    return Next::original_instruction;
}

// 0x7D4D8, before a command of a local player is finished
Next on_input(Registers& game) {
    the_mod().on_input(game.integer(3), game.object<game::UserCommand>(4));
    return Next::original_instruction;
}

// 0x7D8F4, first instruction of the function for button events
Next on_button(Registers& game) {
    const bool used_by_menu = the_mod().on_button(game.integer(3), game.integer(4));
    return used_by_menu ? return_to_caller(game) : Next::original_instruction;
}

// 0x2BADA4, first instruction of the function that takes ammo out of the clip
Next on_take_ammo(Registers& game) {
    return the_mod().settings().unlimited_ammo ? return_to_caller(game) : Next::original_instruction;
}

// 0x2B0C20, the game compares r3 with 0: does the player have the perk for rapid fire?
Next on_check_fire_perk(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[3] = 1;
    return Next::original_instruction;
}

// 0x2B0C40, f1 is the part of the normal delay that is left with this perk
Next on_fire_delay(Registers& game) {
    if (the_mod().settings().rapid_fire) game.f[1] = config::rapid_fire_delay;
    return Next::original_instruction;
}

// 0x2B746C, r4 counts the shots since the trigger was pulled. After the first one, some weapons stop.
Next on_count_shot(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[4] = 0;
    return Next::original_instruction;
}

// 0x2B0D2C, r3 is the number of shots in a burst. From 2 on, the weapon takes a break after them.
Next on_check_burst(Registers& game) {
    if (the_mod().settings().rapid_fire) game.r[3] = 0;
    return Next::original_instruction;
}

// 0x2BEFFC, the game is about to multiply the recoil by f30
Next on_recoil(Registers& game) {
    if (the_mod().settings().no_recoil) game.f[30] = 0.0;
    return Next::original_instruction;
}

} // extern "C"
