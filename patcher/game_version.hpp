//----------------------------------------
// File:      game_version.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "elf_file.hpp"

//----------------------------------------
// What to do with a game that offsets.hpp doesn't describe
//----------------------------------------
enum class UnknownVersion { stop, go_ahead };

//----------------------------------------
// Searches every signature and compares the result with the address in offsets.hpp. Differences are printed.
// Throws if there are some, except with UnknownVersion::go_ahead.
//----------------------------------------
void check_version(const ElfFile& game, UnknownVersion choice);

//----------------------------------------
// Prints the tables of offsets.hpp with the addresses of this game
//----------------------------------------
void print_places(const ElfFile& game);
