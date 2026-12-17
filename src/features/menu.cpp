#include "features/menu.hpp"

#include "game/functions.hpp"

#include <cstddef>
#include <type_traits>

namespace {

// One line of the menu. It hides the type of its setting behind two functions that work with the number of the choice.
struct Row {
    const char* name;
    Choices choices;
    int (*get)(const Settings& settings, int player_number);
    void (*set)(Settings& settings, int player_number, int choice);
};

template <auto setting>
constexpr Row row(const char* name) {
    using Value = std::remove_cvref_t<decltype(Settings{}.*setting)>;
    if constexpr (std::is_same_v<Value, PerPlayer>) {
        return {name, choices_of(bool{}),
                [](const Settings& settings, int player) { return static_cast<int>((settings.*setting)[player]); },
                [](Settings& settings, int player, int choice) { (settings.*setting)[player] = choice != 0; }};
    } else {
        return {name, choices_of(Value{}),
                [](const Settings& settings, int) { return static_cast<int>(settings.*setting); },
                [](Settings& settings, int, int choice) { settings.*setting = static_cast<Value>(choice); }};
    }
}

constexpr std::array rows{
    row<&Settings::enemy_boxes>("Enemy boxes"),
    row<&Settings::snap_lines>("Snap lines"),
    row<&Settings::health_bars>("Health bars"),
    row<&Settings::distance>("Distance"),
    row<&Settings::show_enemies>("Show"),
    row<&Settings::aimbot>("Aimbot"),
    row<&Settings::aim_target>("Aim at"),
    row<&Settings::aim_speed>("Aim speed"),
    row<&Settings::aim_range>("Aim range"),
    row<&Settings::auto_fire>("Auto fire"),
    row<&Settings::center_dot>("Center dot"),
    row<&Settings::status_panel>("Status panel"),
    row<&Settings::hide_game_hud>("Hide game HUD"),
    row<&Settings::theme>("Color"),
    row<&Settings::rapid_fire>("Rapid fire"),
    row<&Settings::no_recoil>("No recoil"),
    row<&Settings::unlimited_ammo>("Unlimited ammo"),
    row<&Settings::god_mode>("God mode"),
};
constexpr int row_count = static_cast<int>(rows.size());

// The menu must not cover the money display of Survival, which starts at 640. More rows make each row smaller.
constexpr float menu_top = 104.F;
constexpr float header_height = 46.F;
constexpr float footer_height = 34.F;
constexpr float space_for_rows = 640.F - menu_top - header_height - footer_height;
constexpr float row_height_design = min(24.F, space_for_rows / row_count);
static_assert(row_height_design >= 18.F, "too many rows to read them");

constexpr int wrap(int index, int count) { return (index + count) % count; }

void change(const Row& row, int step, Settings& settings, int player_number) {
    const int count = static_cast<int>(row.choices.size());
    row.set(settings, player_number, wrap(row.get(settings, player_number) + step, count));
}

} // namespace

bool Menu::press(MenuKey key, bool aiming, Settings& settings, int player_number) {
    if (key == MenuKey::left && aiming) {
        open_ = !open_;
    } else if (!open_) {
        return false;
    } else {
        switch (key) {
        case MenuKey::up: selected_ = wrap(selected_ - 1, row_count); break;
        case MenuKey::down: selected_ = wrap(selected_ + 1, row_count); break;
        case MenuKey::left: change(rows[selected_], -1, settings, player_number); break;
        case MenuKey::right: change(rows[selected_], +1, settings, player_number); break;
        }
    }
    used_press_[static_cast<std::size_t>(key)] = true;
    return true;
}

bool Menu::release(MenuKey key) {
    bool& used = used_press_[static_cast<std::size_t>(key)];
    const bool ours = used;
    used = false;
    return ours;
}

void Menu::animate() {
    const int now = game_milliseconds();
    float seconds = static_cast<float>(now - last_draw_) * .001F;
    last_draw_ = now;
    if (!(seconds > 0.F && seconds < .1F)) seconds = .016F;
    opened_ += ((open_ ? 1.F : 0.F) - opened_) * min(1.F, seconds * 12.F);
    highlight_ += (static_cast<float>(selected_) - highlight_) * min(1.F, seconds * 18.F);
}

void Menu::draw(const View& view, const Settings& settings) {
    animate();
    if (opened_ < .02F) return;

    const Canvas& canvas = view.canvas;
    const Color accent_color = accent(settings.theme).faded(opened_);
    const float row_height = canvas.y(row_height_design);
    const float header = canvas.y(header_height);
    const float footer = canvas.y(footer_height);
    const float padding = canvas.x(16.F);
    const float edge = canvas.x(6.F);
    const Box box{canvas.x(70.F - (1.F - opened_) * 60.F), canvas.y(menu_top), canvas.x(350.F),
                  header + row_height * row_count + footer};
    const float left = box.x + padding;
    const float right = box.right() - padding;

    canvas.rounded_rectangle(box, canvas.y(6.F), colors::panel.faded(.88F * opened_));
    canvas.rectangle({box.x + edge, box.y, box.width - 2.F * edge, canvas.y(2.F)}, accent_color);
    canvas.text("SPEC OPS", left, box.y + canvas.y(12.F), canvas.y(22.F), colors::white.faded(opened_));
    canvas.text("erarnitox.de", right, box.y + canvas.y(15.F), canvas.y(16.F), accent_color, Align::right);

    const float highlight_top = box.y + header + highlight_ * row_height;
    canvas.rectangle({box.x + edge, highlight_top, box.width - 2.F * edge, row_height}, accent_color.faded(.20F));
    canvas.rectangle({box.x + edge, highlight_top, canvas.x(3.F), row_height}, accent_color);

    float top = box.y + header + canvas.y(4.F);
    for (int i = 0; i < row_count; ++i, top += row_height) {
        const Row& row = rows[i];
        const int choice = row.get(settings, view.player_number);
        const bool is_off = row.choices.data() == choice_names::off_on.data() && choice == 0;
        canvas.text(row.name, left, top, canvas.y(17.F), colors::white.faded((i == selected_ ? 1.F : .72F) * opened_));
        canvas.text(row.choices[choice], right, top, canvas.y(17.F),
                    is_off ? colors::gray.faded(.8F * opened_) : accent_color, Align::right);
    }
    canvas.text("D-pad: select / change     L1 + D-pad left: close", left, box.bottom() - canvas.y(24.F),
                canvas.y(13.F), colors::light_gray.faded(.85F * opened_));
}
