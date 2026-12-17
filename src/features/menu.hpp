// The settings menu: L1 + D-pad left opens it, the D-pad changes the settings.
#pragma once

#include "settings.hpp"
#include "ui/view.hpp"

enum class MenuKey { up, down, left, right };

class Menu {
public:
    // Both return true if the menu used the button. The game must not see it then.
    bool press(MenuKey key, bool aiming, Settings& settings, int player_number);
    bool release(MenuKey key);

    void close() { open_ = false; }
    void draw(const View& view, const Settings& settings);

private:
    void animate();

    bool open_ = false;
    int selected_ = 0;
    std::array<bool, 4> used_press_{}; // per key: its release belongs to the menu, too

    int last_draw_ = 0;     // in milliseconds
    float opened_ = 0.F;    // 0 = closed, 1 = open
    float highlight_ = 0.F; // row of the moving highlight
};
