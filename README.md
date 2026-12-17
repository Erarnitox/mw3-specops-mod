# MW3 Spec Ops Mod (PS3)

A Spec Ops mod for Modern Warfare 3 on PlayStation 3, made by reverse engineering the game with
radare2 and Ghidra. It adds an enemy overlay, an aimbot, a settings menu, switchable god mode and
40 sentry guns, written in modern C++ and placed in unused space inside the game's own executable.

No Sony SDK, no PRX loader, no changed game data. One file on the console is replaced.

![The enemy overlay in Survival: a green box around an enemy in view](docs/images/overlay.jpg)

| The menu | Sentry guns |
|---|---|
| ![The settings menu](docs/images/menu.jpg) | ![A row of sentry guns in Survival](docs/images/sentries.jpg) |

*Captured on a PS3.*

> **Spec Ops and campaign only.** The multiplayer executable (`default_mp.self`) is not touched.
> Please keep it that way.

## What it does

| Feature | Details |
|---|---|
| Enemy overlay | Boxes, snap lines, health bars, distance. Green = in view, red = behind cover |
| Aimbot | Turns to the visible enemy nearest the crosshair while you hold L1. Speed, range and target are adjustable |
| Menu | 18 settings, 5 accent colors, works with the D-pad |
| God mode | On at the start. Can be switched off per player during the game |
| Weapons | Unlimited ammo, rapid fire (about 3.3x fire rate, full auto), no recoil. On at the start, each can be switched off in the menu |
| Sentry guns | 40 at once instead of 2, placeable almost anywhere, usable by any player, and yours can't be destroyed |
| Survival credits | Earned 10 times faster |

### Controls

| Buttons | Action |
|---|---|
| L1 + D-pad left | Open or close the menu |
| D-pad | Up/down selects, left/right changes a setting |
| L3 + R3 for 0.4 s | God mode off / on |
| L3 + R3 for 3 s | Kill yourself (to end a round) |

## What you need

- A PS3 that runs custom firmware, with an FTP server running
- Your own copy of Modern Warfare 3, **BLES01431 with update 1.24**. Other versions won't work: every address is different
- Linux with `bash`, `curl`, `strings` and [radare2](https://github.com/radareorg/radare2)
- `scetool` with its `data/` folder next to it. Both are in the
  [0.1 release of SELF_Resigner_Linux](https://github.com/Erarnitox/SELF_Resigner_Linux/releases/tag/0.1).
  Unpack it and copy `bin/tool/scetool` to `bin/scetool`

Signing is uncompressed, for custom firmware. PS3HEN is untested and probably needs a compressed build.

## Install

```bash
git clone https://github.com/Erarnitox/mw3-specops-mod
cd mw3-specops-mod
export SCETOOL=/path/to/bin/scetool

./mod.sh fetch 192.168.0.10     # your PS3's IP. Copies your game files into work/
./mod.sh decrypt                # also checks that you have the right version
./mod.sh patch                  # or: ./mod.sh patch basic
./mod.sh sign                   # signs, decrypts again and compares
./mod.sh upload 192.168.0.10    # replaces default.self and reads it back
```

Quit the game completely and start it again. "erarnitox.de" in the top right corner of the main menu
means the mod is running.

**Uninstall:** `./mod.sh restore 192.168.0.10`. Keep `work/default.self`, it is your backup.

**See what changed:** open `work/default.elf` and `work/patched.elf` in `eboot_diff`, which is part of newer
[SELF_Resigner_Linux](https://github.com/Erarnitox/SELF_Resigner_Linux) releases. It shows both versions side by side.

`patch basic` applies only ten changed instructions (permanent god mode, weapons, sentry placement)
and adds no code. It is the best place to start if you want to learn how this works.

## Good to know

- Trophies: 50,000 credits unlocks "Get Rich or Die Trying", and you will get there fast.
- The campaign uses the same file, so god mode and the weapon changes work there too.
- Enemy features need your console to host: solo, split screen, or co-op as host. Split screen and
  co-op have had the least testing. Only play co-op with someone who runs the same build.
- Menu settings go back to their defaults when the game restarts.

## How it works

Fourteen instructions in the game now jump into 26 KB of new code, which sits in the padding between two
segments of the executable. [docs/how-it-works.md](docs/how-it-works.md) explains how each place was
found, what every patch does, and how the hooks work. [docs/architecture.md](docs/architecture.md) explains
the code and how to add a setting, a feature or a hook.

```
mod.sh            install script
patches/          the changes as radare2 scripts (full.r2, basic.r2)
src/              the mod, in C++23
  features/       aimbot, menu, enemy overlay, god mode, ...
  hooks/          where the game calls the mod
  game/           addresses, structures and functions of the game
  ui/             drawing
patcher/          puts the compiled mod into the game and writes full.r2
tests/            checks that run the patched game code in qemu
tools/xref.py     finds who uses an address, string or function
tools/scripts.py  extracts compiled game scripts from your own .ff files
```

### Build from source

Needs a recent `clang` (tested with 23), `lld`, `cmake` 3.25, `ninja` and the headers of libstdc++ (tested with 16). No PS3 SDK.

```bash
./mod.sh build              # instead of ./mod.sh patch
ctest --preset default      # needs qemu-ppc64 and python3
./mod.sh sign
```

The sentry limit and the credit multiplier are in `src/config.hpp`, the defaults of the menu in `src/settings.hpp`.

## Credits

- [MW3-Invasion](https://github.com/jordywastaken/MW3-Invasion) and
  [PS3-MW3-SpecOps-ModMenu](https://github.com/GuillaumeMrNiato/PS3-MW3-SpecOps-ModMenu): function names and first addresses
- [MW3-mod-menus-2026](https://github.com/richard1222/MW3-mod-menus-2026): a list of MW3 mods
- [ps3-ckit](https://github.com/tge-was-taken/ps3-ckit): not used here, but the tool to look at if you have the SDK and want to load a PRX
- [SELF_Resigner_Linux](https://github.com/Erarnitox/SELF_Resigner_Linux): decrypting, signing and comparing
- scetool by naehrwert, with NPDRM support by flatz
- Built together with Claude Code

## License

The code in this repository is under the [MIT License](LICENSE). It contains no game files and no keys.
Modern Warfare 3 belongs to Activision. This project is not connected to Activision, Infinity Ward,
Sledgehammer Games or Sony.
