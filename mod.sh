#!/usr/bin/env bash
# Builds the mod from YOUR OWN copy of the game. Nothing from the game is in this repository.
#
#   ./mod.sh fetch <ps3-ip>      download EBOOT.BIN and default.self over FTP into work/
#   ./mod.sh decrypt             work/default.self  -> work/default.elf
#   ./mod.sh patch [full|basic]  work/default.elf   -> work/patched.elf   (needs radare2)
#   ./mod.sh build [release]     the same as patch, but compiles src/ first (needs clang, lld, cmake, ninja)
#   ./mod.sh sign                work/patched.elf   -> work/out/default.self
#   ./mod.sh upload <ps3-ip>     copy the signed file to the console and read it back
#   ./mod.sh restore <ps3-ip>    put the original default.self back
#
# decrypt and sign need scetool and its data/ folder: SCETOOL=/path/to/scetool ./mod.sh decrypt
set -euo pipefail
cd "$(dirname "$0")"

GAME=/dev_hdd0/game/BLES01431/USRDIR
SELF_SHA=9bdb3527533ba33b80a4477ddbf078319ee56b7b5e4c7e76339f1cbc34665e9f   # default.self, BLES01431 1.24
ELF_SHA=0904571c4da916ae2db0e085ebd329ddc6cdbd307aa90d2e0a79082740b16e43    # the same file, decrypted
FULL_SHA=$(cat patches/full.sha256)                                         # patches/full.r2 applied
BASIC_SHA=dff46c5141d0480e0b38c41bb889ca0307b0e18cf6c971615c7ab25545539055  # patches/basic.r2 applied

die()   { echo "error: $*" >&2; exit 1; }
need()  { [ -f "$1" ] || die "$1 is missing. $2"; }
check() { echo "$2  $1" | sha256sum -c --quiet - >/dev/null 2>&1; }
sce()   { # scetool looks for data/ in the current folder
    local tool; tool=$(realpath "${SCETOOL:-$(command -v scetool || true)}" 2>/dev/null) || true
    [ -x "${tool:-}" ] || die "scetool not found. Set SCETOOL=/path/to/scetool"
    [ -f "$(dirname "$tool")/data/keys" ] || die "no data/keys next to $tool"
    (cd "$(dirname "$tool")" && "$tool" "$@")
}
loader_key() { # the game's loader (EBOOT.BIN) passes this key when it starts default.self
    need work/EBOOT.BIN "Copy it from $GAME on your console."
    sce -d "$PWD/work/EBOOT.BIN" "$PWD/work/EBOOT.ELF" >/dev/null
    local key; key=$(strings -n 15 work/EBOOT.ELF | grep -xE '[A-Za-z]{12}Key' | head -1) || true
    [ -n "$key" ] || die "no loader key found in EBOOT.BIN"
    printf '%s' "$key" | od -An -tx1 -v | tr -d ' \n' | head -c 32
    printf '00'
}

mkdir -p work/out
case "${1:-}" in
fetch)
    [ -n "${2:-}" ] || die "usage: $0 fetch <ps3-ip>"
    for f in EBOOT.BIN default.self; do
        [ -e "work/$f" ] && { echo "work/$f already exists, keeping it"; continue; }
        curl -fsS "ftp://$2$GAME/$f" -o "work/$f.part" && mv "work/$f.part" "work/$f"
    done
    check work/default.self $SELF_SHA && echo "default.self is the supported version" \
        || echo "warning: default.self is not the unmodified BLES01431 1.24 file" ;;
decrypt)
    need work/default.self "Copy it from $GAME on your console."
    key=$(loader_key)
    sce -l "$key" -d "$PWD/work/default.self" "$PWD/work/default.elf" >/dev/null
    check work/default.elf $ELF_SHA || die "this is not BLES01431 1.24 (or it is already modified)"
    echo "work/default.elf is clean BLES01431 1.24" ;;
patch)
    v=${2:-full}; case $v in full) want=$FULL_SHA; opt=-n ;; basic) want=$BASIC_SHA; opt= ;; *) die "full or basic?" ;; esac
    need work/default.elf "Run: $0 decrypt"
    check work/default.elf $ELF_SHA || die "work/default.elf is not the clean file"
    cp -f work/default.elf work/patched.elf; chmod u+w work/patched.elf
    r2 $opt -w -q -i "patches/$v.r2" work/patched.elf >/dev/null 2>&1 || true
    check work/patched.elf $want || die "the patched file has an unexpected checksum"
    echo "work/patched.elf ($v) is ready" ;;
build)
    need work/default.elf "Run: $0 decrypt"
    cmake --preset default >/dev/null
    cmake --build --preset default
    cp -f build/patched.elf work/patched.elf
    if [ "${2:-}" = release ]; then # what ./mod.sh patch gives to people who don't compile
        cp -f build/full.r2 patches/full.r2
        sha256sum build/patched.elf | cut -d' ' -f1 > patches/full.sha256
        echo "patches/full.r2 is updated"
    fi
    echo "work/patched.elf is ready. Test it with: ctest --preset default" ;;
sign)
    need work/patched.elf "Run: $0 patch"; need work/default.self "The original is the template for signing."
    key=$(loader_key)
    sce -v -t "$PWD/work/default.self" -0 SELF -1 FALSE -s TRUE -2 0019 \
        -3 1010000001000003 -4 01000002 -5 NPDRM -A 0001000000000000 -6 0004000000000000 \
        -b FREE -c USPRX -l "$key" -f EP0002-BLES01431_00-MW3P000000000124 -g default.self \
        -e "$PWD/work/patched.elf" "$PWD/work/out/default.self" >/dev/null
    sce -l "$key" -d "$PWD/work/out/default.self" "$PWD/work/roundtrip.elf" >/dev/null
    cmp work/patched.elf work/roundtrip.elf || die "the signed file does not decrypt back to the patched file"
    rm -f work/roundtrip.elf
    echo "work/out/default.self is signed and checked" ;;
upload|restore)
    [ -n "${2:-}" ] || die "usage: $0 $1 <ps3-ip>"
    [ "$1" = upload ] && f=work/out/default.self || f=work/default.self
    need "$f" "Run the earlier steps first."
    check work/default.self $SELF_SHA || die "work/default.self is not the original file, so you would have no backup"
    curl -fsS -T "$f" "ftp://$2$GAME/default.self"
    curl -fsS "ftp://$2$GAME/default.self" -o work/readback.self
    cmp "$f" work/readback.self || die "the file on the console differs. Run this step again before starting the game"
    rm -f work/readback.self
    echo "done. Quit the game completely before you start it again" ;;
*)  sed -n '2,13s/^# \{0,1\}//p' "$0"; exit 1 ;;
esac
