#include "features/button_combo.hpp"

#include "features/damage.hpp"
#include "game/functions.hpp"
#include "game/world.hpp"

namespace {

constexpr int toggle_time = 400; // milliseconds
constexpr int kill_time = 3000;

// "gmb" shows a message in bold, \x15 marks text that isn't translated.
constexpr const char* message_on = "gmb \"\x15God mode ^2ON\"";
constexpr const char* message_off = "gmb \"\x15God mode ^1OFF^7 - keep holding to die\"";

} // namespace

void ButtonCombo::update(game::Entity& player, game::Client& client, const game::UserCommand& command,
                         Settings& settings) {
    const int number = client.number;
    if (number < 0 || number >= game::max_players) return;
    Hold& hold = holds_[number];
    bool& god_mode = settings.god_mode[number];

    const int now = game::level().time;
    if (now < hold.last_update) { // time went backwards: a new level, or the same one again
        hold = {};
        god_mode = true;
    }
    hold.last_update = now;

    if (!command.all_pressed(game::UserCommand::sprint | game::UserCommand::melee)) {
        hold.pressed = false;
        hold.progress = Progress::none;
        return;
    }
    if (!hold.pressed) {
        hold.pressed = true;
        hold.start = now;
        return;
    }

    const int held = now - hold.start;
    if (hold.progress == Progress::none && held >= toggle_time) {
        hold.progress = Progress::toggled;
        god_mode = !god_mode;
        game_send_command(number, god_mode ? message_on : message_off);
    } else if (hold.progress == Progress::toggled && held >= kill_time) {
        hold.progress = Progress::killed;
        if (player.health > 0) god_mode = true; // for the next round
        kill_player(player, client);
    }
}
