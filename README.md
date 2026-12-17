# MW3 Spec Ops Mod (PS3)

A Spec Ops mod for Modern Warfare 3 on PlayStation 3.
It adds an enemy overlay, an aimbot, a settings menu, switchable god mode.
Written in modern C++23 and placed in unused space inside the game's own executable.

![Screenshot](docs/images/overlay.jpg)

| The menu | Sentry guns |
|---|---|
| ![menu](docs/images/menu.jpg) | ![sentries](docs/images/sentries.jpg) |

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

## Requirements

**Console and game**

- A PS3 with custom firmware and a running FTP server. Signing is uncompressed, so PS3HEN probably doesn't work
- Your own copy of Modern Warfare 3, **BLES01431 with update 1.24**. Other versions need
  [other addresses](docs/development.md#adjust-for-other-versions)

**PC with Linux**

| Program | Version | Used for |
|---|---|---|
| `clang` and `lld` | Tested with 23 | Compiling for the PS3. No Sony SDK needed |
| `cmake` and `ninja` | CMake 3.25 or newer | Building |
| Headers of `libstdc++` | GCC 14 or newer, tested with 16 | C++ standard library. They come with GCC |
| `bash`, `curl`, `binutils` | Any | `mod.sh` |
| `scetool` with its `data/` folder | 0.1 release of [SELF_Resigner_Linux](https://github.com/Erarnitox/SELF_Resigner_Linux/releases/tag/0.1) | Decrypting and signing. Unpack the release and copy `bin/tool/scetool` to `bin/scetool` |

On Arch Linux: `sudo pacman -S --needed clang lld cmake ninja gcc curl binutils`

## Usage

```bash
git clone https://github.com/Erarnitox/mw3-specops-mod
cd mw3-specops-mod
export SCETOOL=/path/to/bin/scetool

./mod.sh fetch 192.168.0.10     # the IP of your PS3. Copies your game files into work/
./mod.sh decrypt                # also checks that you have the right version
./mod.sh build                  # compiles the mod and puts it into the game
./mod.sh sign                   # signs, decrypts again and compares
./mod.sh upload 192.168.0.10    # replaces default.self and reads it back
```

**Uninstall:** `./mod.sh restore 192.168.0.10`. Keep `work/default.self`, it is your backup.

**Customize:** the sentry limit, the credit multiplier and the fire rate are in `src/config.hpp`, the defaults of the
menu in `src/settings.hpp`. Build, sign and upload again after a change.

**Another version of the game:** the build stops, because every address is different. `./mod.sh find` searches the new
addresses, and `--at-your-own-risk` goes ahead anyway. Please read
[Adjust for other versions](docs/development.md#adjust-for-other-versions) first.

## For developers

Fourteen instructions in the game jump into 26 KB of new code, which sits in the padding between two segments of the
executable.

- [docs/development.md](docs/development.md): how to get started, how to add a setting, a feature or a hook, and how to
  adjust the mod for other versions

```
mod.sh                  all steps from your game files to the console
src/                    the mod, in C++23. Runs on the PS3
  game/offsets.hpp      every address, signature and offset of the game
  game/                 types, variables and functions of the game
  hooks/                where the game calls the mod
  features/             aimbot, menu, enemy overlay, god mode, ...
  ui/                   drawing
  settings.hpp          settings of the menu
  config.hpp            fixed numbers
patcher/                puts the compiled mod into the game. Runs on your PC
```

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
