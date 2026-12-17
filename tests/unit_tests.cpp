// Checks that need neither the game nor a PS3. Most of them already run while this file compiles.
#include "../patcher/instructions.hpp"
#include "settings.hpp"
#include "support/math.hpp"
#include "support/text.hpp"

#include <array>
#include <print>
#include <stdexcept>
#include <string_view>

namespace {

constexpr bool near(float a, float b) { return absolute(a - b) < .01F; }

// ---- Texts
static_assert(std::string_view{(Text{} << "Enemies " << 12).c_str()} == "Enemies 12");
static_assert(std::string_view{(Text{} << 0 << "/" << -2147483647 - 1).c_str()} == "0/-2147483648");
static_assert(std::string_view{(Text{} << "this text is longer than the 31 characters").c_str()}.size() == 31);

// ---- Angles
static_assert(near(atan2_degrees(1.F, 1.F), 45.F) && near(atan2_degrees(1.F, 0.F), 90.F));
static_assert(near(atan2_degrees(0.F, -1.F), 180.F) && near(atan2_degrees(-1.F, -1.F), -135.F));
static_assert(near(atan2_degrees(0.F, 0.F), 0.F));
static_assert(near(wrap_degrees(190.F), -170.F) && near(wrap_degrees(-725.F), -5.F));
static_assert(wrap_degrees(__builtin_nanf("")) == 0.F && !within({0.F, __builtin_nanf(""), 0.F}, 1.F));

// ---- Every choice of an enum has a name
static_assert(choices_of(ShowEnemies::visible_only).size() == 2);
static_assert(choices_of(AimMode::always).size() == 3);
static_assert(choices_of(AimTarget::body).size() == 2);
static_assert(choices_of(AimSpeed::instant).size() == 3);
static_assert(choices_of(AimRange::everywhere).size() == 4);
static_assert(choices_of(Theme::red).size() == 5);

// ---- Branches. The examples are real instructions of the game.
static_assert(ppc::branch(0x22E20, 0x21F18, true) == 0x4BFFF0F9);
static_assert(ppc::branch(0x13FC54, 0x140698) == 0x48000A44);

using Moved = std::array<ppc::Instruction, 4>;
constexpr ppc::Address slot = 0x693000;

// lwz r21, 0x10c(r31): stays the same, then back to the next instruction
static_assert(ppc::moved(0x82BF010C, 0x13FC58, slot) ==
              Moved{0x82BF010C, ppc::branch(slot + 4, 0x13FC5C), ppc::nop, ppc::nop});
// bl 0x21f18: the same target from the new place
static_assert(ppc::moved(0x4BFFF0F9, 0x22E20, slot) ==
              Moved{ppc::branch(slot, 0x21F18, true), ppc::branch(slot + 4, 0x22E24), ppc::nop, ppc::nop});
// beq 0x2b0cb8: jumps over the way back
static_assert(ppc::moved(0x41820094, 0x2B0C24, slot) ==
              Moved{0x41820008, ppc::branch(slot + 4, 0x2B0C28), ppc::branch(slot + 8, 0x2B0CB8), ppc::nop});

bool rejects_far_branch() {
    try {
        (void)ppc::branch(0x10000, 0x10000 + 0x2000000);
    } catch (const std::out_of_range&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    const bool ok = rejects_far_branch();
    std::println("{}", ok ? "ALL PASS" : "FAIL: a branch over 32 MB was accepted");
    return ok ? 0 : 1;
}
