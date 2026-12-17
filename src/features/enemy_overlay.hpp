// Boxes, snap lines, health bars and distances of all enemies.
#pragma once

#include "features/enemy_list.hpp"
#include "settings.hpp"
#include "ui/view.hpp"

void draw_enemy_overlay(const View& view, const Settings& settings, const EnemyList& enemies);
