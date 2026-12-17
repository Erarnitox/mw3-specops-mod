//----------------------------------------
// File:      script_edits.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/structs.hpp"

//----------------------------------------
// Changes the compiled scripts of Survival in memory, right after the game has loaded them
//----------------------------------------
void edit_script(game::Script& script);
