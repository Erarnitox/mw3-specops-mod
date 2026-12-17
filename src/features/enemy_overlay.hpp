//----------------------------------------
// File:      enemy_overlay.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "features/enemy_list.hpp"
#include "settings.hpp"
#include "ui/view.hpp"

//----------------------------------------
// Draws boxes, snap lines, health bars and distances of all enemies
//----------------------------------------
void draw_enemy_overlay(const View& view, const Settings& settings, const EnemyList& enemies);
