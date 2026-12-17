# Architecture

The mod is written in C++23 and built with CMake. This page explains where things are, why, and how to add something.

## Overview

```
 the game                                                        the screen
    |  runs into one of 14 hooks                                     ^
    v                                                                |
 hooks/      translates: registers in, a call of the mod out         |
    v                                                                |
 mod.cpp     the only place that knows all features                  |
    v                                                                |
 features/   aimbot, menu, enemy overlay, god mode, ...  ------->  ui/
    v                                                                |
 game/       addresses, structures and functions of the game  <------+
```

Includes only point downwards. `game/` doesn't know that there is a menu, and a feature doesn't know which
register contained the player.

| Folder | Responsibility | Changes when |
|---|---|---|
| `src/hooks` | Where the game calls us, and which instructions we replace | a new place in the game is needed |
| `src/mod.cpp` | Which feature reacts to which event | a feature is added or removed |
| `src/features` | What the mod does, one file per feature | a feature should behave differently |
| `src/ui` | Drawing: `Canvas` (shapes, text) and `View` (a player's part of the screen) | drawing should work or look differently |
| `src/game` | What we know about the game's memory | the game has another version |
| `src/settings.hpp` | What the player can change in the menu | a setting is added |
| `src/config.hpp` | Fixed numbers, such as the sentry limit | you want other limits |
| `patcher` | Runs on the PC, puts the compiled mod into the game | the file format changes |

## Design rules

They follow the advice in Klaus Iglberger's *C++ Software Design*.

1. **One reason to change per file.** The table above is the test: if a change touches several folders, something is
   in the wrong place.
2. **Dependencies are visible.** Features get what they need as parameters. They don't reach for global variables, and
   they don't know each other. `Mod` connects them. The one global access, `the_mod()`, is only for `hooks.cpp`,
   because the game can't pass us an object.
3. **Free functions first.** A feature is only a class if it has to remember something. The overlay is a function, the
   aimbot is a class because it stays on its target.
4. **Open for new things without changing old ones.** The menu doesn't know any setting. Each row hides the type of its
   setting behind two small functions (`Row` in `menu.cpp`), and `choices_of()` is overloaded for each type.
5. **Values instead of pointers and inheritance.** There are no base classes and no memory allocation.
   "Maybe nothing" is a `std::optional`.
6. **Mistakes should stop the build.** Offsets in game structures, sizes of script edits, the number of menu rows
   and the memory limits are checked by the compiler or the linker. The patcher checks every original instruction.

## How to add something

### A setting

1. `src/settings.hpp`: `bool my_setting = true;`
2. `src/features/menu.cpp`: `row<&Settings::my_setting>("My setting"),`

That's all. The rows get smaller when there are more of them. For more than on and off, add an `enum class`, its
texts in `choice_names` and one line for `choices_of`.

### A feature

1. Write `src/features/my_feature.hpp` and `.cpp`, and add the `.cpp` to `CMakeLists.txt`.
2. Call it from the event that fits in `src/mod.cpp`. If it has to remember something, make it a member of `Mod`.

| Event | When |
|---|---|
| `on_draw_below_hud`, `on_draw_above_hud` | Every frame in a match, for each local player |
| `on_frame_end` | Every frame, also in the main menu |
| `on_input` | Before the input of a local player is used |
| `on_button` | A button was pressed or released |
| `on_player_think` | The game logic handles a player, also players on other consoles |

### A hook

1. `src/hooks/hooks.S`: one line with the address, the instruction that is there now, the function and a description:
   `HOOK 0x2BEFFC, 0x546305AC, on_recoil, "no recoil"`
2. `src/hooks/hooks.cpp`: the function. It runs before the original instruction and can change any register:

```cpp
Next on_recoil(Registers& game) {
    if (the_mod().settings().no_recoil) game.f[30] = 0.0;
    return Next::original_instruction;
}
```

`return_to_caller(game)` skips a whole function (only on its first instruction), and `jump_to(address)` continues
somewhere else. Any instruction can be hooked, except a conditional call (`bcl`), and the patcher tells you about that.

### A function of the game

Add its address in `src/game/functions.S` and its declaration in `src/game/functions.hpp`.

### A change of a single instruction

Add a line to the table in `src/hooks/patches.cpp`.

## Limits of this environment

- **No operating system.** No exceptions, no memory allocation, and only parts of the standard library. `array`,
  `span` and `optional` are fine. Headers that need the C library don't compile, for example `string_view`.
- **Variables start with zeros.** The mod's file has no room for start values. The linker stops if there is one.
  `the_mod()` creates everything on first use, so members of `Mod` can have normal start values.
- **There are 1,248 bytes for variables**, and about 160 of them are free. The linker stops when they are full.
- **No AltiVec.** The hooks don't save its registers, so the compiler must not use them.

## Tests

`ctest --preset default` runs them all. They only check what the game or the player can observe, so they don't need
to change when the code is reorganized.

| Test | Checks |
|---|---|
| `unit` | Math, texts, moved branches. Needs no game, and most of it runs while compiling |
| `hooks` | No register of the game changes by accident |
| `gameplay` | God mode, kill, script changes, turrets |
| `overlay`, `visibility`, `health_bars` | A made-up match: every draw call, the aimbot, the menu |
| `weapons` | Each weapon setting: off like the original game, on like the fixed patches |

All except `unit` run the patched game in `qemu-ppc64`.
