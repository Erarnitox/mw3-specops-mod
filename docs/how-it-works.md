# How it works

All addresses are virtual addresses in the decrypted `default.self` of BLES01431, update 1.24.
**File offset = address - 0x10000.** `patches/full.r2` uses file offsets (`r2 -n`), `patches/basic.r2`
uses virtual addresses.

## 1. Finding the right file

`EBOOT.BIN` is the obvious target, and the wrong one. Decrypted, it is 71 KB with no gameplay in it.
Its `main` builds the path `%s/default.self` and starts that file, passing a license key that is stored
as plain text. `default.self` is the campaign and Spec Ops (7 MB), `default_mp.self` is multiplayer.

## 2. Finding the gameplay code

The executable has no symbols. What it does have are the names of its settings (dvars), such as
`player_damageMultiplier`. Each one leads to the code that uses it:

1. Find the text: `/ player_damageMultiplier` gives `0x4d570c`.
2. Find who uses that address. PowerPC loads it in two halves, `lis r5, 0x4d` and `addic r3, r5, 0x570c`,
   so search for the second half: `/x 30..570c` gives one hit, `0x14a744`. This is where the setting is registered.
3. The call returns a pointer, stored by `stw r3, -0x18f4(r4)` at `0x12ee70c`. Search for a load with the
   same half: `/x 8...e70c` gives `0x13fd10`, inside the function at `0x13f9b0`. That is **the damage function**.

`tools/xref.py` does the same in one step.

| Started from | Led to |
|---|---|
| `player_damageMultiplier` | `0x13F9B0`, every hit on anything |
| `perk_weapRateMultiplier` | `0x2B0A08`, the delay between shots |
| `turretSentryRestrictUsageToOwner` | `0x1A5E14`, who may use a sentry |
| `sentry_placement_*` | `0x3085F8`, where a sentry may stand |
| Open source mods | `0x2BADA4`, taking ammo out of the clip |

## 3. Patches of one instruction (`patches/basic.r2`)

| Address | Before | After | Effect |
|---|---|---|---|
| `0x13FC88` | `beq 0x13fc94` | `nop` | The check for the game's own god mode bit always succeeds. Enemies don't come through here |
| `0x2BADA4` | `stdu r1, -0x90(r1)` | `blr` | The ammo function returns before it does anything |
| `0x2B0C24` | `beq 0x2b0cb8` | `nop` | The rapid fire perk is always on |
| `0x2B0C3C` | `lfs f1, 8(r4)` | `lfs f1, -0x2c44(r3)` | Its divisor is now an existing 0.3 from elsewhere in the file |
| `0x2B7468` | `addic r4, r4, 1` | `li r4, 0` | The shot counter stays at 0, so every weapon is automatic |
| `0x2B0D30` | `blt 0x2b0da8` | `b 0x2b0da8` | No 200 ms pause after a burst |
| `0x2BEFC4` | `beq 0x2beffc` | `fsubs f30, f30, f30` | Recoil is multiplied by x - x = 0 |
| `0x1A5E14` | `beq 0x1a5e38` | `b 0x1a5e38` | Any player may use any sentry |
| `0x308874` | `beq cr1, 0x308884` | `b 0x308884` | Sentries can stand on slopes |
| `0x308990` | `bne 0x30899c` | `b 0x30899c` | No free space needed around the base |

In the full build, only the three sentry patches look like this. God mode, ammo, rapid fire and recoil can be
switched off in the menu, so they are hooks there (section 5), and the instructions above are back to normal.

## 4. The code cave

```
file offset   0x000000 ............ 0x682AE8 | zeros | 0x690000 ............ 0x6AF7D0
address       0x010000 .. text ..... 0x692AE8 | cave  | 0x6A0000 .. data .... 
```

Segments start on 64 KB pages. The code ends at `0x692AE8` and the data starts at `0x6A0000`, so the file
contains **54,552 zero bytes** that nobody uses. The program header doesn't load them, because the text
segment ends at `0x682AE8`. Changing its size to `0x690000` (header offsets `0x60` and `0x68`) makes the
cave part of the executable text segment. The mod uses 26 KB of it, from `0x692B00`.

Code in the cave can't be written to at run time, so the mod also needs memory for its variables. The data
segment is enlarged the same way, up to its next 64 KB page (header offset `0xA0`, `0x1F0C318` to `0x1F10000`):
15.6 KB for settings, the enemy list and more turrets.

## 5. Hooks

A hook replaces one instruction with a jump into the cave. A branch reaches 32 MB in both directions, so one
instruction is enough.

```
0x2BEFFC   rlwinm r3, r3, 0, 0x16, 0x16   ->   b hook

hook:
    save all registers
    call on_recoil(registers)       # C++. It can read and change every register
    restore all registers
    rlwinm r3, r3, 0, 0x16, 0x16    # the original instruction, put here by the patcher
    b 0x2BF000                      # continue in the game
```

A branch contains the distance to its target, so it can't simply be copied to another place. The patcher builds a
new one (`patcher/instructions.hpp`). Because of that, a hook works at almost any instruction.

| Address | Function | Used for |
|---|---|---|
| `0x13FC58` | `on_damage` | God mode per player, sentries that can't be destroyed |
| `0x12FF14` | `on_player_think` | L3 + R3: god mode, kill |
| `0x239A40` | `on_script_loaded` | Changes game scripts in memory when they load |
| `0x22E20` | `on_draw_below_hud` | Draws enemies, below the game's HUD |
| `0x22EFC` | `on_draw_above_hud` | Draws the status panel and menu, above the HUD |
| `0x85748` | `on_frame_end` | Draws the watermark on every frame, menus included |
| `0x7D4D8` | `on_input` | Enemy list and aimbot, before the input is sent |
| `0x7D8F4` | `on_button` | Menu buttons |
| `0x2BADA4` | `on_take_ammo` | Unlimited ammo: skips the function |
| `0x2B0C20` | `on_check_fire_perk` | Rapid fire: pretends that the player has the perk |
| `0x2B0C40` | `on_fire_delay` | Rapid fire: makes the perk stronger |
| `0x2B746C` | `on_count_shot` | Full auto: the shot counter stays at 0 |
| `0x2B0D2C` | `on_check_burst` | No pause after a burst |
| `0x2BEFFC` | `on_recoil` | No recoil: the factor becomes 0 |

### C++ without an SDK

The code is compiled by a normal clang for 64-bit PowerPC Linux. It uses a newer calling convention than the game
(ELFv2 and ELFv1) and needs its own TOC pointer in `r2`. `src/hooks/hooks.S` and `src/game/functions.S` translate in
both directions: they switch `r2`, save registers and move the ninth and all later arguments.

## 6. Scripts

The sentry limit and the credits aren't in the executable but in compiled scripts inside the `.ff` files,
which are signed. The mod leaves those files alone. `on_script_loaded` runs after a script is loaded, recognizes
it by its length, compares the old bytes and replaces them in memory.

| Script | Change |
|---|---|
| `can_buy_sentry` | `count < 2` becomes `count < 40`, and the limit of one per player is skipped |
| Credits | `credits += earned` becomes `credits += earned * 10` |

The engine itself has room for only 32 turrets and stops with an error after that. The pool moved to the new
memory with 56 places, which changed 13 instructions.

## 7. Two bugs worth knowing

**Every enemy was red.** The game traces a line to each enemy and stores the result as a flag. The code that
builds the flag is `lis r29, 8`. Read as `li`, that is 8. But `lis` loads into the *upper* half: `0x80000`.
The tests missed it because they set the same wrong bit themselves. `tests/test_visibility.py` now runs the
game's own code to set the flag.

**Juggernaut health bars never moved.** When a script sets `health`, the engine also sets the maximum
(`0x175594`). Juggernaut scripts give back part of each hit, so health and maximum were always equal. The
overlay now remembers the highest value it has seen. Helicopters carry 20,000 extra health and count as shot
down below that, so it is subtracted.

## Useful addresses

| Address | Meaning |
|---|---|
| `0x10EEAD8` | Entities, `0x270` bytes each: `+0x10C` player, `+0x114` AI, `+0x118` vehicle, `+0x11C` turret, `+0x13C` flags, `+0x150` health, `+0x154` max health |
| `0x7560DC` | The same entities as drawn by the client, `0x188` bytes each |
| `0x10E6128` | Level: `+4` entities, `+8` count, `+0x34` time in ms |
| `0x6AE2C8` | The game's TOC (`r2`) |
| `0x6E4AB4` | Client game state, `0x38890` per player: `+0x15AF0` player state, `+0x208B0` camera |

## Tests

`ctest --preset default` loads the patched executable into `qemu-ppc64` and drives it through the debugger interface:
made-up enemies go into the game's memory, the real patched code runs, and the draw calls are checked.
Five checks need the compiled scripts from your own game:
`python3 tools/scripts.py work/scripts patch_survival.ff common_survival.ff`
