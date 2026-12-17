// The small things on the screen: status panel, center dot, watermark, and hiding the game's own display.
#pragma once

#include "settings.hpp"
#include "ui/view.hpp"

void draw_center_dot(const View& view, const Settings& settings);
void draw_status_panel(const View& view, const Settings& settings, int enemies_alive);
void draw_watermark(const Canvas& canvas, const Settings& settings);

class GameHud {
public:
    void update(const Settings& settings);

private:
    bool hidden_by_us_ = false;
};
