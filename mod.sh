#!/usr/bin/env bash
#----------------------------------------
# File:      mod.sh
# Author:    erarnitox - David Partsch
# Email:     david@erarnitox.de
# Website:   https://erarnitox.de
# Copyright: (c) 2026 David Partsch
# License:   MIT
# Date:      2026-12-17
# Revision:  6f8fec1
#----------------------------------------
#
# Builds the mod from YOUR OWN copy of the game. Nothing from the game is in this repository.
#
#   ./mod.sh fetch <ps3-ip>     download EBOOT.BIN and default.self over FTP into work/
#   ./mod.sh decrypt            work/default.self -> work/default.elf
#   ./mod.sh build              compiles the mod and puts it into the game -> build/patched.elf
#   ./mod.sh sign               build/patched.elf -> work/out/default.self
#   ./mod.sh upload <ps3-ip>    copy the signed file to the console and read it back
#   ./mod.sh restore <ps3-ip>   put the original default.self back
#   ./mod.sh find [file]        print the addresses of another version for src/game/offsets.hpp
#
# decrypt and sign need scetool and its data/ folder: export SCETOOL=/path/to/scetool
# With --at-your-own-risk, every step accepts other versions of the game than the one in src/game/offsets.hpp.
#
set -euo pipefail
cd "$(dirname "$0")"

#----------------------------------------
# Messages and small checks
#----------------------------------------
die() {
  echo "error: $*" >&2
  exit 1
}

need() { # <file> <what to do if it is missing>
  [ -f "$1" ] || die "$1 is missing. $2"
}

has_sha256() { # <file> <sha256>
  echo "$2  $1" | sha256sum -c --quiet - >/dev/null 2>&1
}

#----------------------------------------
# Reads a value from the namespace "version" in offsets.hpp
#----------------------------------------
version() { # <name>
  sed -n "s/.* $1 = \"\(.*\)\";.*/\1/p" src/game/offsets.hpp
}

#----------------------------------------
# Stops if a file belongs to another version, or only warns if the user wants to take the risk
#----------------------------------------
check_version() { # <file> <sha256>
  if has_sha256 "$1" "$2"; then
    echo "$1 is the original file of $GAME_NAME"
  elif [ "$AT_YOUR_OWN_RISK" = ON ]; then
    echo "warning: $1 is not the original file of $GAME_NAME. Going ahead at your own risk" >&2
  else
    die "$1 is not the original file of $GAME_NAME: another version, or already changed.
Adjust src/game/offsets.hpp (see docs/development.md), or add --at-your-own-risk"
  fi
}

#----------------------------------------
# Runs scetool in its own folder, because it looks for data/ in the current one
#----------------------------------------
sce() {
  local tool
  tool=$(realpath "${SCETOOL:-$(command -v scetool || true)}" 2>/dev/null) || true
  [ -x "${tool:-}" ] || die "scetool not found. Set SCETOOL=/path/to/scetool"
  [ -f "$(dirname "$tool")/data/keys" ] || die "no data/keys next to $tool"
  (cd "$(dirname "$tool")" && "$tool" "$@")
}

#----------------------------------------
# The loader of the game (EBOOT.BIN) passes this key when it starts default.self
#----------------------------------------
loader_key() {
  need work/EBOOT.BIN "Copy it from $GAME_FOLDER on your console."
  sce -d "$PWD/work/EBOOT.BIN" "$PWD/work/EBOOT.ELF" >/dev/null
  local key
  key=$(strings -n 15 work/EBOOT.ELF | grep -xE '[A-Za-z]{12}Key' | head -1) || true
  [ -n "$key" ] || die "no loader key found in EBOOT.BIN"
  printf '%s' "$key" | od -An -tx1 -v | tr -d ' \n' | head -c 32
  printf '00'
}

#----------------------------------------
# The steps
#----------------------------------------
fetch() { # <ps3-ip>
  local file
  for file in EBOOT.BIN default.self; do
    if [ -e "work/$file" ]; then
      echo "work/$file already exists, keeping it"
    else
      curl -fsS "ftp://$1$GAME_FOLDER/$file" -o "work/$file.part"
      mv "work/$file.part" "work/$file"
    fi
  done
  check_version work/default.self "$(version self_sha256)"
}

decrypt() {
  need work/default.self "Run: $0 fetch <ps3-ip>"
  local key
  key=$(loader_key)
  rm -f work/default.elf
  sce -l "$key" -d "$PWD/work/default.self" "$PWD/work/default.elf" >/dev/null
  need work/default.elf "scetool could not decrypt work/default.self."
  check_version work/default.elf "$(version elf_sha256)"
}

build() {
  need work/default.elf "Run: $0 decrypt"
  cmake --preset default -D AT_YOUR_OWN_RISK="$AT_YOUR_OWN_RISK" >/dev/null
  cmake --build --preset default
  echo "build/patched.elf is ready"
}

sign() {
  need build/patched.elf "Run: $0 build"
  need work/default.self "The original is the template for signing."
  local key
  key=$(loader_key)
  sce -v -t "$PWD/work/default.self" -0 SELF -1 FALSE -s TRUE -2 0019 \
    -3 1010000001000003 -4 01000002 -5 NPDRM -A 0001000000000000 -6 0004000000000000 \
    -b FREE -c USPRX -l "$key" -f "$(version content_id)" -g default.self \
    -e "$PWD/build/patched.elf" "$PWD/work/out/default.self" >/dev/null
  sce -l "$key" -d "$PWD/work/out/default.self" "$PWD/work/roundtrip.elf" >/dev/null
  cmp build/patched.elf work/roundtrip.elf || die "the signed file does not decrypt back to the patched file"
  rm -f work/roundtrip.elf
  echo "work/out/default.self is signed and checked"
}

send() { # <file> <ps3-ip>
  need "$1" "Run the earlier steps first."
  need work/default.self "It is your backup, so nothing is uploaded without it."
  check_version work/default.self "$(version self_sha256)"
  curl -fsS -T "$1" "ftp://$2$GAME_FOLDER/default.self"
  curl -fsS "ftp://$2$GAME_FOLDER/default.self" -o work/readback.self
  cmp "$1" work/readback.self || die "the file on the console differs. Run this step again before starting the game"
  rm -f work/readback.self
  echo "done. Quit the game completely before you start it again"
}

find_places() { # <default.elf>
  need "$1" "Run: $0 decrypt --at-your-own-risk"
  mkdir -p build
  "${CXX:-clang++}" -std=c++23 -O2 -Isrc patcher/*.cpp -o build/find_places
  build/find_places find "$1"
}

#----------------------------------------
# Reads the command line
#----------------------------------------
AT_YOUR_OWN_RISK=OFF
arguments=()
for argument in "$@"; do
  if [ "$argument" = --at-your-own-risk ]; then AT_YOUR_OWN_RISK=ON; else arguments+=("$argument"); fi
done
set -- "${arguments[@]}"

GAME_NAME="$(version title_id) with update $(version update)"
GAME_FOLDER="/dev_hdd0/game/$(version title_id)/USRDIR"
mkdir -p work/out

case "${1:-}" in
fetch | upload | restore)
  [ -n "${2:-}" ] || die "usage: $0 $1 <ps3-ip>"
  case "$1" in
  fetch) fetch "$2" ;;
  upload) send work/out/default.self "$2" ;;
  restore) send work/default.self "$2" ;;
  esac
  ;;
decrypt) decrypt ;;
build) build ;;
sign) sign ;;
find) find_places "${2:-work/default.elf}" ;;
*)
  sed -n '13,25s/^# \{0,1\}//p' "$0"
  exit 1
  ;;
esac
