# Developer guide

- [How to get started](#how-to-get-started)
- [Where things are](#where-things-are)
- [How to add something](#how-to-add-something)
- [Adjust for other versions](#adjust-for-other-versions)
- [Design rules](#design-rules)
- [Limits of this environment](#limits-of-this-environment)
- [Code style](#code-style)

## How to get started

You need the tools from the [README](../README.md#requirements) and your own copy of the game.

1. **Get the game file.** The build needs `work/default.elf`.

   ```bash
   export SCETOOL=/path/to/bin/scetool
   ./mod.sh fetch 192.168.0.10
   ./mod.sh decrypt
   ```

2. **Build.** `./mod.sh build` does the same as these two lines:

   ```bash
   cmake --preset default
   cmake --build --preset default
   ```

   | Result | What it is |
   |---|---|
   | `build/patcher` | The program that puts the mod into the game. Runs on your PC |
   | `build/memory.ld` | The free space in your game file, found by the patcher. The linker puts the mod there |
   | `build/mod.elf` | The compiled mod, with a list of changes to the game |
   | `build/patched.elf` | The game with the mod |
   | `build/compile_commands.json` | For clangd, so that your editor understands the code |

3. **Make a small change.** Set `credit_multiplier` in `src/config.hpp` to 20, for example.

4. **Try it on the console.**

   ```bash
   ./mod.sh build && ./mod.sh sign && ./mod.sh upload 192.168.0.10
   ```

   Quit the game completely before you start it again.
   If it doesn't start, `./mod.sh restore 192.168.0.10` puts the original file back.

5. **Read the code in this order:** 
	- `src/hooks/hooks.cpp` (where the game calls us), 
	- `src/mod.cpp` (what happens then)
	- and one feature, such as `src/features/hud.cpp`.

## Where things are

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

Includes only point downwards. `game/` doesn't know that there is a menu, and a feature doesn't know which register
contained the player.

| Place | Responsibility | Changes when |
|---|---|---|
| `src/game/offsets.hpp` | **Every address, signature and offset** | the game has another version |
| `src/game` | Types, variables and functions of the game | we learn something new about the game |
| `src/hooks` | Where the game calls us, and which instructions we replace | a new place in the game is needed |
| `src/mod.cpp` | Which feature reacts to which event | a feature is added or removed |
| `src/features` | What the mod does, one file per feature | a feature should behave differently |
| `src/ui` | Drawing: `Canvas` (shapes, text) and `View` (a player's part of the screen) | drawing should work or look differently |
| `src/settings.hpp` | What the player can change in the menu | a setting is added |
| `src/config.hpp` | Fixed numbers, such as the sentry limit | you want other limits |
| `patcher` | Checks the version, finds signatures, puts the mod into the game | the file format changes |

## How to add something

### A setting

1. `src/settings.hpp`: `bool my_setting = true;`
2. `src/features/menu.cpp`: `row<&Settings::my_setting>("My setting"),`

That's all. The rows get smaller when there are more of them. For more than on and off, add an `enum class`, its
texts in `choice_names` and one function `choices_of`.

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

1. `src/game/offsets.hpp`: the place, in the table `hooks`.

   ```cpp
   Place{"on_recoil", 0x2BEFFC, "546305AC EC2107B2 2C030000 EFBE0772 41820014 3C60????"},
   ```

2. `src/hooks/hooks.cpp`: the function, and a line in the table at the end of the file. The function runs before the
   original instruction and can change any register.

   ```cpp
   static Next on_recoil(Registers& game) {
     if (the_mod().settings().no_recoil) game.f[30] = 0.0;
     return Next::original_instruction;
   }

   hook<handlers::on_recoil>("on_recoil", "no recoil"),
   ```

`return_to_caller(game)` skips a whole function (only on its first instruction), and `jump_to(address)` continues
somewhere else. Any instruction can be hooked, except a conditional call (`bcl`), and the patcher tells you about that.

### A function of the game

Add the place to the table `functions` in `src/game/offsets.hpp`, and the parameters to `src/game/functions.hpp`:

```cpp
inline constexpr Function<address_of("milliseconds"), std::int32_t()> milliseconds;
```

Now `game::milliseconds()` works like any other function.

### A change of a single instruction

Add the place to the table `patches` in `src/game/offsets.hpp`, and what to do there to the table in
`src/hooks/patches.cpp`.

### How to write a signature

A signature is the code at a place, written as hexadecimal instructions. It has to fit to exactly one place in the game.

| Written as | Meaning |
|---|---|
| `7C0802A6` | Exactly this instruction |
| `4???????` | The marked digits can be different. Use this for the distance in `b` and `bl`, and for halves of addresses, because they change with every version |
| `>82BF010C` | The place is this instruction. Without `>`, it is the first one |
| `3C60HHHH`, `3063LLLL` | Upper and lower half of an address. The place is this address, so this is for variables |

Six instructions are usually enough. `pd 6 @ 0x2beffc` in radare2 shows them with their bytes. `./mod.sh find` tells
you if a signature fits to several places or to none.

## Adjust for other versions

**The short version:** replace the tables in `src/game/offsets.hpp` with the output of `./mod.sh find`, then build.

Every version of the game has its own addresses. The mod was only tested with the version at the top of
`src/game/offsets.hpp`, so the build stops for all others, and also for a file that is already changed.

### 1. Get the file

Start with a clean work folder and set `title_id` in `src/game/offsets.hpp` to the number of your game, because it is
also the name of its folder on the console.

```bash
mv work work_old
./mod.sh fetch 192.168.0.10 --at-your-own-risk
./mod.sh decrypt --at-your-own-risk
```

### 2. Find the new addresses

```bash
./mod.sh find
```

This searches the signature of every place and prints the tables of `offsets.hpp` again, with the new addresses:

```
Place{"on_recoil", 0x2BF07C, "546305AC EC2107B2 ..."}, // was 0x2BEFFC
Place{"on_input", 0x7D4D8, "D03C0058 63E30000 ..."}, // NOT FOUND, please search it by hand
```

Copy the value of `toc` and the rows into the namespace `places`. Two kinds of places need your help:

- **NOT FOUND:** the code around the place is different. Find it in the old version with radare2 or Ghidra, look for the
  same function in the new one, and write a new signature. [how-it-works.md](how-it-works.md#2-finding-the-gameplay-code)
  shows how to search. Check the registers in `hooks.cpp` too, because they can be different there.
- **NOT UNIQUE:** the signature fits to several places. Compare them and choose one, then make the signature longer.

The free space for the mod needs no work: the patcher finds it in the game file.

### 3. Update the rest of `offsets.hpp`

| What | Where the new value comes from |
|---|---|
| `title_id`, `update` | The folder of the game on the console, and its information in the menu (Triangle) |
| `content_id` | `scetool -i work/default.self` |
| `self_sha256`, `elf_sha256` | `sha256sum work/default.self work/default.elf` |
| namespace `offsets` | Members of structures. They usually stay the same between updates of one game. If a feature shows nonsense, compare the functions that use the structure |
| namespace `script_places` | Scripts of Survival, see below |

The compiler checks that the members in `structs.hpp` are where `offsets.hpp` says. If two members move directly next to
each other, remove the `Gap` between them.

**Scripts.** If a script is different, the mod doesn't touch it: the sentry limit stays at 2 and credits at 1x,
but nothing breaks. For new values, you need the compiled scripts from `patch_survival.ff` and `common_survival.ff`.
The repository had a small program for that until commit `6f8fec1`:

```bash
git show 6f8fec1:tools/scripts.py > scripts.py
python3 scripts.py work/scripts patch_survival.ff common_survival.ff
```

Search the bytes of the `_signature` in the files. `script_size` is the size of the `.bc` file that contains them.

### 4. Build and try

```bash
./mod.sh build
./mod.sh sign
./mod.sh upload 192.168.0.10
```

The patcher searches every signature again and only continues if all addresses are right. Test in this order, because
each step needs more of the game: watermark in the main menu, menu in a match, overlay, weapons, god mode, sentries.

### Go ahead at your own risk

With `--at-your-own-risk`, `mod.sh` continues although the version is different:

```bash
./mod.sh build --at-your-own-risk     # the same as cmake --preset default -D AT_YOUR_OWN_RISK=ON
```

You get a warning for every place that doesn't fit, and the patcher writes the changes to the addresses from
`offsets.hpp` anyway. This makes sense if `./mod.sh find` shows no differences, for example for another region with the
same code. **With wrong addresses, the game will crash.** Your console is not in danger, because only `default.self` is
replaced. Keep your original: with this option, nobody checks whether `work/default.self` really is the original.
