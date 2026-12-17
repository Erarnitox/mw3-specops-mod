#include "features/script_edits.hpp"

#include "config.hpp"

#include <array>
#include <cstdint>
#include <span>

namespace {

using Bytes = std::span<const std::uint8_t>;

struct Edit {
    std::uint32_t script_size; // scripts have no name here, so we recognize them by their size
    std::uint32_t offset;
    Bytes before;
    Bytes after;
};

// can_buy_sentry: skip the part that allows only one sentry per player in co-op.
constexpr std::uint8_t one_per_player[]{0x78, 0x00, 0x02, 0x03};
constexpr std::uint8_t skip_one_per_player[]{0x78, 0x00, 0x1B, 0x03};

// can_buy_sentry: the second byte is the number in "count < 2".
constexpr std::uint8_t two_sentries[]{0x04, 0x02, 0x84, 0x01};
constexpr std::uint8_t more_sentries[]{0x04, config::max_sentries, 0x84, 0x01};

// "credits += earned" becomes "credits += earned * 10". The new code is longer, so it also takes the place of
// the instructions after it.
constexpr std::uint8_t earn_credits[]{0x45, 0x30, 0x39, 0xDB, 0x1D, 0x8A, 0x44, 0x39, 0xDB, 0x30,
                                      0x0E, 0x97, 0x4B, 0x00, 0x0E, 0x79, 0x00, 0x06, 0x30, 0x0E};
constexpr std::uint8_t times = config::credit_multiplier;
constexpr std::uint8_t earn_more_credits[]{0x04, times, 0x8C, 0x45, 0x30, 0x39, 0xDB, 0x1D, 0x8A, 0x44,
                                           0x39, 0xDB,  0x7B, 0x00, 0x00, 0x00, 0x1B, 0x00, 0x30, 0x0E};

// Both scripts exist in two versions: in patch_survival.ff and in common_survival.ff.
constexpr std::array edits{
    Edit{0x252B, 0x1FCF, one_per_player, skip_one_per_player},
    Edit{0x2554, 0x1FF8, one_per_player, skip_one_per_player},
    Edit{0x252B, 0x1FF1, two_sentries, more_sentries},
    Edit{0x2554, 0x201A, two_sentries, more_sentries},
    Edit{0x31DC, 0x2202, earn_credits, earn_more_credits},
    Edit{0x3040, 0x20EC, earn_credits, earn_more_credits},
};

constexpr bool is_safe(const Edit& edit) {
    return edit.before.size() == edit.after.size() && edit.offset + edit.before.size() <= edit.script_size;
}
static_assert([] {
    for (const Edit& edit : edits)
        if (!is_safe(edit)) return false;
    return true;
}());

bool matches(const std::uint8_t* code, Bytes expected) {
    for (const std::uint8_t byte : expected)
        if (*code++ != byte) return false;
    return true;
}

} // namespace

void edit_script(game::Script& script) {
    for (const Edit& edit : edits) {
        if (edit.script_size != script.size) continue;
        std::uint8_t* code = script.code.get() + edit.offset;
        if (!matches(code, edit.before)) continue; // not the script that we expected
        for (const std::uint8_t byte : edit.after) *code++ = byte;
    }
}
