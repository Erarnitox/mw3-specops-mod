//----------------------------------------
// File:      patches.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "hooks/patch.hpp"

#include "config.hpp"
#include "game/memory.hpp"

//----------------------------------------
// The game has memory for 32 turrets and stops with an error after that. We give it a larger place.
// mod.ld puts it at the end of our memory.
//----------------------------------------
inline constexpr std::size_t turret_size = 0x100;
[[gnu::section(".bss.turret_pool"), gnu::used]] static std::byte turret_pool[config::turret_pool_size * turret_size];

//----------------------------------------
// A conditional branch that is now always taken
//----------------------------------------
static consteval Patch always_branch(const char* place, const char* reason) {
  return {static_cast<std::uint32_t>(game::address_of(place)), PatchKind::always_branch, {}, patch_reason(reason)};
}

//----------------------------------------
// Another number in an instruction
//----------------------------------------
static consteval Patch number(const char* place, std::uint64_t value, const char* reason) {
  return {
    static_cast<std::uint32_t>(game::address_of(place)), PatchKind::number, {.number = value}, patch_reason(reason)};
}

//----------------------------------------
// The address of our turret pool. An instruction has only room for half of an address, so there are two kinds.
//----------------------------------------
static consteval Patch turret_pool_address(const char* place, PatchKind half, const char* reason) {
  return {static_cast<std::uint32_t>(game::address_of(place)), half, {.variable = turret_pool}, patch_reason(reason)};
}

//----------------------------------------
// All changes of single instructions: the name in offsets.hpp, the new value, and what it is for
//----------------------------------------
[[gnu::section(".patches"), gnu::used]] static constexpr Patch patches[]{
  always_branch("sentry_owner_check", "any player may use a sentry"),
  always_branch("sentry_slope_check", "sentry: no slope limit"),
  always_branch("sentry_space_check", "sentry: no free space needed around it"),

  turret_pool_address("turret_pool_init_upper", PatchKind::upper_address, "turret pool: address (init)"),
  turret_pool_address("turret_pool_init_lower", PatchKind::lower_address, "turret pool: address (init)"),
  turret_pool_address("turret_pool_free_upper", PatchKind::upper_address, "turret pool: address (free slot check)"),
  turret_pool_address("turret_pool_free_lower", PatchKind::lower_address, "turret pool: address (free slot check)"),
  turret_pool_address("turret_pool_spawn_upper", PatchKind::upper_address, "turret pool: address (spawn)"),
  turret_pool_address("turret_pool_spawn_lower", PatchKind::lower_address, "turret pool: address (spawn)"),

  number("turret_pool_init_size", config::turret_pool_size / 8, "turret pool: size (init, groups of 8)"),
  number("turret_pool_free_size", config::turret_pool_size, "turret pool: size (free slot check)"),
  number("turret_pool_spawn_size_1", config::turret_pool_size, "turret pool: size (spawn)"),
  number("turret_pool_spawn_size_2", config::turret_pool_size, "turret pool: size (spawn)"),
  number("turret_pool_error_size", config::turret_pool_size, "turret pool: size (error text)"),
  number("turret_pool_save_size", config::turret_pool_size, "turret pool: size (save check)"),
  number("turret_pool_load_size", config::turret_pool_size, "turret pool: size (load check)"),
};
