//----------------------------------------
// File:      offsets.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

//----------------------------------------
// The version of the game that this file describes. mod.sh and CMakeLists.txt
// read these lines, too: keep the form  name = "value";
//----------------------------------------
namespace version {
  inline constexpr const char* title_id = "BLES01431";
  inline constexpr const char* update = "1.24";
  inline constexpr const char* content_id = "EP0002-BLES01431_00-MW3P000000000124";
  // clang-format off
  inline constexpr const char* self_sha256 = "9bdb3527533ba33b80a4477ddbf078319ee56b7b5e4c7e76339f1cbc34665e9f";
  inline constexpr const char* elf_sha256 = "0904571c4da916ae2db0e085ebd329ddc6cdbd307aa90d2e0a79082740b16e43";
  // clang-format on
} // namespace version

//----------------------------------------
// A place in the game: a function, an instruction or a variable.
//
// The signature describes the code at this place, so that the patcher can check
// the address and find it again in other versions (./mod.sh find):
//
//   7C0802A6  an instruction, as in the file
//   4???????  the marked digits can be different
//   >82BF010C the place is this instruction. Without >, it is the first one
//   3C60HHHH  the upper half of the address of a variable
//   3063LLLL  the lower half of the address of a variable
//----------------------------------------
struct Place {
  const char* name;
  std::uint32_t address;
  const char* signature;
};

//----------------------------------------
// Every address that the mod uses. After a new version of the game, replace the
// tables with the output of: ./mod.sh find
//----------------------------------------
namespace places {
  //----------------------------------------
  // Value of register r2 while the game runs ("table of contents")
  //----------------------------------------
  inline constexpr std::uint32_t toc = 0x6AE2C8;

  // clang-format off
  //----------------------------------------
  // Functions that we call. Their parameters are in functions.hpp
  //----------------------------------------
  inline constexpr std::array functions{
    Place{"draw_rect",     0x35B7F8,  "78630020 4E800020 >F821FF41 7C0802A6 F80100D0 DB010080"},
    Place{"draw_quad",     0x35CB0C,  "F821FF91 7C0802A6 F8010080 3CE0???? 3CC0???? 80E7????"},
    Place{"draw_text",     0x35C0C0,  "F821FF71 7C0802A6 F80100A0 3900FFFF 39200000 80C1010C"},
    Place{"text_width",    0x349318,  "F821FF51 7C0802A6 F80100C0 3CC07FFF FB610088 38E00000"},
    Place{"viewport",      0x96BB4,   "3C80???? 8084???? 2C040001 2C840003 2F040002 2F840000"},
    Place{"skeleton",      0x212938,  "38210070 4E800020 >3C80???? 78630FA4 3084???? 7C6307B4 3CA0????"},
    Place{"bone_position", 0x2A688,   "F821FF41 7C0802A6 F80100D0 FBC100B0 38E000FE FB8100A0"},
    Place{"milliseconds",  0x1E339C,  "F821FF91 7C0802A6 F8010080 3C60???? 8063???? 2C030000 4082001C"},
    Place{"send_command",  0x2D94C8,  "F821FF91 7C0802A6 F8010080 60850000 60640000 3CC0????"},
    Place{"damage",        0x13F9B0,  "F821FAB1 7C0802A6 F8010560 DBE10548 FA8104E8 60940000"},
  };

  //----------------------------------------
  // Variables that we read or change. Their types are in world.hpp
  //----------------------------------------
  inline constexpr std::array variables{
    Place{"level",          0x10E6128, "3F60HHHH 1C7E0270 FBE100A8 337BLLLL FB810090 60BF0000"},
    Place{"entities",       0x10EEAD8, "3FE0HHHH 30810070 33FFLLLL 807F0114 4??????? 33BF0270"},
    Place{"drawn_entities", 0x7560DC,  "3C60HHHH 7F44E014 3063LLLL 7B5A0020 809A0000 78853E24"},
    Place{"local_views",    0x6E4AB4,  "3FC0HHHH 2C1D0000 33DELLLL 83834034 7F9C07B4 41820120"},
    Place{"connections",    0x851CD8,  "3D00HHHH 7C671814 30E8LLLL 7D031814 7C634014 7C6307B4"},
    Place{"input_states",   0x851FFC,  "3CA0HHHH 3CE0???? 30A5LLLL 2C040000 7C651814 FBC10080"},
    Place{"screen",         0x874D7C,  "3FE0HHHH 3C803F80 33FFLLLL 33C10080 80BF0154 80DF0158"},
    Place{"fonts",          0x1D9DFB0, "3C60HHHH 80BF0218 38C00003 3063LLLL C03F0000 809E0094"},
    Place{"bone_names",     0x1693380, "3C80HHHH 33A4LLLL 60640000 A07E0144 A3BD0004 4???????"},
    Place{"draw_hud",       0x830D2C,  "3C80HHHH 38600000 8084LLLL 88840008 2C040000 4182001C"},
  };

  //----------------------------------------
  // Instructions where the game calls us. The functions are in hooks/hooks.cpp
  //----------------------------------------
  inline constexpr std::array hooks{
    Place{"on_damage",          0x13FC58,  "82BF010C 2C150000 418201CC 63E30000 4??????? 2C030000"},
    Place{"end_of_damage",      0x140698,  "E8010560 7C0803A6 CBE10548 EA2104D0 EA4104D8 EA6104E0"},
    Place{"on_player_think",    0x12FF14,  "3C600000 C03E0024 3CA00000 6063AE18 60A5AE1C 3C800000"},
    Place{"on_script_loaded",   0x239A40,  "83DF0014 3C60???? 809F000C 33FE0001 7FDE2014 7BFF0020"},
    Place{"on_draw_below_hud",  0x22E20,   "63E30000 >4??????? 63E30000 4??????? 3C60???? 6063????"},
    Place{"on_draw_above_hud",  0x22EFC,   "63E30000 4??????? FFE00890 C3D70004 FC1FF000 418200C8"},
    Place{"on_frame_end",       0x85748,   "4??????? 63FE0000 63C30000 4??????? 63C30000 4???????"},
    Place{"on_input",           0x7D4D8,   "D03C0058 63E30000 63A40000 >4??????? 80610070 80810074"},
    Place{"on_button",          0x7D8F4,   "98C30010 4E800020 >F821FF71 7C0802A6 F80100A0 FBE10088"},
    Place{"on_take_ammo",       0x2BADA4,  "F821FF71 7C0802A6 F80100A0 FBA10078 90810030 607D0000"},
    Place{"on_check_fire_perk", 0x2B0C20,  "2C030000 41820094 3C80???? 3C60???? 3863???? 8084????"},
    Place{"on_fire_delay",      0x2B0C40,  "41820094 3C80???? 3C60???? 3863???? 8084???? C0430000 C0240008 >FC011000 4082003C 30740200 30940204 78630020 78840020 83830000"},
    Place{"on_count_shot",      0x2B746C,  "28040004 90830000 4081000C 38800004 90830000 E80100E0"},
    Place{"on_check_burst",     0x2B0D2C,  "2C030002 41800078 2C030004 41810070 63A30000 63C40000"},
    Place{"on_recoil",          0x2BEFFC,  "546305AC EC2107B2 2C030000 EFBE0772 41820014 3C60????"},
  };

  //----------------------------------------
  // Instructions that we replace. The changes are in hooks/patches.cpp
  //----------------------------------------
  inline constexpr std::array patches{
    Place{"sentry_owner_check",       0x1A5E14,  "41820024 A3DE0086 2C1E07FF 41820010 A07F0084 7C1E1800"},
    Place{"sentry_slope_check",       0x308874,  "41860010 38600000 D03E0008 4??????? 3C80???? 306100E8"},
    Place{"sentry_space_check",       0x308990,  "63C70000 4??????? 2C030000 >4082000C 38600000 4???????"},
    Place{"turret_pool_init_upper",   0x19F7F0,  "3C60???? 38C00004 60A40000 3063???? 7CC903A6 7C8607B4"},
    Place{"turret_pool_init_lower",   0x19F7FC,  "3063???? 7CC903A6 7C8607B4 31040100 30E40300 7D0807B4"},
    Place{"turret_pool_init_size",    0x19F7F4,  "38C00004 60A40000 3063???? 7CC903A6 7C8607B4 31040100"},
    Place{"turret_pool_free_upper",   0x1A6278,  "382100B0 4E800020 38C00000 >3C60???? 60C40000 3063????"},
    Place{"turret_pool_free_lower",   0x1A6280,  "3063???? 60850000 7CA707B4 7CE338AE 2C070000 4082000C"},
    Place{"turret_pool_free_size",    0x1A62A8,  "2C060020 4180FFDC 60830000 4E800020 80000000 00000000"},
    Place{"turret_pool_spawn_upper",  0x1A6310,  "3C80???? FB0100A8 60BD0000 FB8100C8 FB6100C0 FB4100B8"},
    Place{"turret_pool_spawn_lower",  0x1A6330,  "3084???? 789C0020 88BC0000 2C050000 41820014 30630001"},
    Place{"turret_pool_spawn_size_1", 0x1A634C,  "2C030020 4180FFE4 2C030020 40820018 3C80???? 38600001"},
    Place{"turret_pool_spawn_size_2", 0x1A6354,  "2C030020 40820018 3C80???? 38600001 3084???? 38A00020"},
    Place{"turret_pool_error_size",   0x1A6368,  "38A00020 4??????? 38A00100 63830000 38800000 4???????"},
    Place{"turret_pool_save_size",    0x199F1C,  "281E0020 40810018 3C80???? 38600001 3084???? 63C50000"},
    Place{"turret_pool_load_size",    0x19A89C,  "28030020 2C830000 40810018 3CA0???? 60640000 3065????"},
  };
  // clang-format on
} // namespace places

//----------------------------------------
// Where the members of the game's structures are, in bytes from their start.
// structs.hpp uses these numbers.
//----------------------------------------
namespace offsets {
  //----------------------------------------
  // Anything that fights: players and soldiers
  //----------------------------------------
  struct Sentient {
    static constexpr std::size_t team = 0x4;
  };

  //----------------------------------------
  // A player, as the game logic sees them
  //----------------------------------------
  struct Client {
    static constexpr std::size_t number = 0x104;
    static constexpr std::size_t unknown_af02 = 0xAF02; // cleared by the script function kill()
  };

  //----------------------------------------
  // Everything that exists in the level
  //----------------------------------------
  struct Entity {
    static constexpr std::size_t type = 0x0;
    static constexpr std::size_t vehicle_team = 0x78;
    static constexpr std::size_t owner = 0x86;
    static constexpr std::size_t in_use = 0xB4;
    static constexpr std::size_t box_center = 0xB8; // then box_half_size
    static constexpr std::size_t origin = 0xEC;
    static constexpr std::size_t client = 0x10C;
    static constexpr std::size_t sentient = 0x114; // then vehicle and turret
    static constexpr std::size_t takes_damage = 0x125;
    static constexpr std::size_t flags = 0x13C;
    static constexpr std::size_t health = 0x150; // then max_health
    static constexpr std::size_t size = 0x270;
  };

  //----------------------------------------
  // The same entity, as it is drawn right now
  //----------------------------------------
  struct DrawnEntity {
    static constexpr std::size_t origin = 0x10;
    static constexpr std::size_t type = 0xC0;
    static constexpr std::size_t number = 0x144;
    static constexpr std::size_t size = 0x188;
  };

  //----------------------------------------
  // What the console knows about a local player
  //----------------------------------------
  struct PlayerState {
    static constexpr std::size_t state = 0x4;
    static constexpr std::size_t base_pitch = 0x60; // then base_yaw
    static constexpr std::size_t player_number = 0x104;
    static constexpr std::size_t health = 0x160;
    static constexpr std::size_t max_health = 0x168;
  };

  //----------------------------------------
  // Position and direction of the view
  //----------------------------------------
  struct Camera {
    static constexpr std::size_t tan_half_fov_x = 0x10; // then all other members
  };

  //----------------------------------------
  // Everything that a player in front of this console sees
  //----------------------------------------
  struct LocalView {
    static constexpr std::size_t player = 0x15AF0;
    static constexpr std::size_t camera = 0x208B0;
    static constexpr std::size_t size = 0x38890;
  };

  //----------------------------------------
  // The view angles that the player controls
  //----------------------------------------
  struct InputState {
    static constexpr std::size_t pitch = 0x58; // then yaw
    static constexpr std::size_t size = 0xBE50;
  };

  //----------------------------------------
  // Connection of a local player to the match
  //----------------------------------------
  struct Connection {
    static constexpr std::size_t state = 0x0;
    static constexpr std::size_t size = 0x198;
  };

  //----------------------------------------
  // The running level
  //----------------------------------------
  struct Level {
    static constexpr std::size_t entities = 0x4; // then entity_count
    static constexpr std::size_t time = 0x34;
  };

  //----------------------------------------
  // The buttons of one player for one moment
  //----------------------------------------
  struct UserCommand {
    static constexpr std::size_t buttons = 0x4;
  };

  //----------------------------------------
  // A compiled script file, right after it was loaded
  //----------------------------------------
  struct Script {
    static constexpr std::size_t size_of_code = 0xC;
    static constexpr std::size_t code = 0x14;
  };

  //----------------------------------------
  // A font of the game
  //----------------------------------------
  struct Font {
    static constexpr std::size_t line_height = 0x4;
  };

  //----------------------------------------
  // Pointers to the loaded fonts
  //----------------------------------------
  struct Fonts {
    static constexpr std::size_t third_choice = 0x38;
    static constexpr std::size_t second_choice = 0x40;
    static constexpr std::size_t first_choice = 0x50;
  };

  //----------------------------------------
  // The part of the screen that belongs to one player
  //----------------------------------------
  struct Viewport {
    static constexpr std::size_t width = 0x20; // then height
  };

  //----------------------------------------
  // The whole screen and what is needed to draw on it
  //----------------------------------------
  struct Screen {
    static constexpr std::size_t default_font = 0x144;
    static constexpr std::size_t width = 0x154; // then height
    static constexpr std::size_t white_material = 0x180;
  };

  //----------------------------------------
  // Numbers of the bone names
  //----------------------------------------
  struct BoneNames {
    static constexpr std::size_t head = 0x8;
  };

  //----------------------------------------
  // A setting of the game ("dvar")
  //----------------------------------------
  struct BoolDvar {
    static constexpr std::size_t value = 0x8;
  };
} // namespace offsets

//----------------------------------------
// Code in the compiled scripts of Survival that we change. Scripts have no name
// when they are loaded, so we recognize them by their size.
//----------------------------------------
namespace script_places {
  //----------------------------------------
  // A position in a script that has this size
  //----------------------------------------
  struct ScriptPlace {
    std::uint32_t script_size;
    std::uint32_t offset;
  };

  //----------------------------------------
  // Each script exists twice: in patch_survival.ff and in common_survival.ff.
  // The signature is the code that has to be there.
  //----------------------------------------
  inline constexpr std::array sentry_per_player{ScriptPlace{0x252B, 0x1FCF}, ScriptPlace{0x2554, 0x1FF8}};
  inline constexpr std::array<std::uint8_t, 4> sentry_per_player_signature{0x78, 0x00, 0x02, 0x03};

  inline constexpr std::array sentry_limit{ScriptPlace{0x252B, 0x1FF1}, ScriptPlace{0x2554, 0x201A}};
  inline constexpr std::array<std::uint8_t, 4> sentry_limit_signature{0x04, 0x02, 0x84, 0x01};

  inline constexpr std::array earn_credits{ScriptPlace{0x31DC, 0x2202}, ScriptPlace{0x3040, 0x20EC}};
  inline constexpr std::array<std::uint8_t, 20> earn_credits_signature{0x45, 0x30, 0x39, 0xDB, 0x1D, 0x8A, 0x44,
                                                                       0x39, 0xDB, 0x30, 0x0E, 0x97, 0x4B, 0x00,
                                                                       0x0E, 0x79, 0x00, 0x06, 0x30, 0x0E};
} // namespace script_places
