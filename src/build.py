#!/usr/bin/env python3
"""Build the extended MW3 (BLES01431 1.24) Spec Ops patch.
usage: build.py clean_default.elf patched_default.elf patches.r2
Needs clang, ld.lld, llvm-mc, llvm-objcopy and llvm-nm."""
import hashlib, os, struct, subprocess, sys, tempfile
src, dst, r2 = sys.argv[1:4]
here = os.path.dirname(os.path.abspath(__file__))
CLEAN = '0904571c4da916ae2db0e085ebd329ddc6cdbd307aa90d2e0a79082740b16e43'
BASE, CAVE, CAVE_END = 0x10000, 0x692B00, 0x6A0000
VARS = 0x25AC340                         # 4 players * 16 bytes
POOL, POOL_N = 0x25AC400, 56             # relocated turret pool (was 32 @ 0x16937e0)
MEM_END = 0x25B0000
STATE = 0x25AFC00                        # overlay.c variables, 1 KB
MAX_SENTRIES = 40                        # leaves 16 pool slots for the map / enemies
CREDIT_X = 10
assert VARS + 64 <= POOL and POOL + POOL_N * 0x100 <= STATE and STATE + 0x400 <= MEM_END

d = bytearray(open(src, 'rb').read())
assert hashlib.sha256(d).hexdigest() == CLEAN, 'not the clean default.elf'
log = []
def patch(va, old, new, why):
    o = va - BASE
    cur = struct.unpack_from('>I', d, o)[0]
    assert cur == old, f'{va:#x}: found {cur:08x}, expected {old:08x}'
    struct.pack_into('>I', d, o, new)
    log.append((va, f'{new:08x}', why))
def bl(at, to): return 0x48000001 | ((to - at) & 0x3FFFFFC)
def b(at, to): return bl(at, to) & ~1
hi = lambda v: ((v + 0x8000) >> 16) & 0xFFFF
lo = lambda v: v & 0xFFFF

# --- script patches: (bytecode length, offset, original bytes, new bytes) ---
S = []
def script(length, off, old, new):
    old, new = bytes.fromhex(old), bytes.fromhex(new)
    assert len(old) == len(new) and len(old) % 4 == 0
    for i in range(0, len(old), 4):
        if old[i:i+4] != new[i:i+4]: S.append((length, off + i, old[i:i+4], new[i:i+4]))
for length, fn in ((0x252B, 0x1FC8), (0x2554, 0x1FF1)):   # armory, can_buy_sentry
    script(length, fn + 7,    '78000203', '78001b03')     # co-op: skip "one per player"
    script(length, fn + 0x29, '04028401', f'04{MAX_SENTRIES:02x}8401')
for length, at in ((0x31DC, 0x2202), (0x3040, 0x20EC)):   # credits earned
    script(length, at, '453039db1d8a4439db300e974b000e790006300e',
                       f'04{CREDIT_X:02x}8c453039db1d8a4439db7b0000001b00300e')
table = b''.join(struct.pack('>II', l, o) + a + b for l, o, a, b in S) + bytes(16)

# --- added code ---
with tempfile.TemporaryDirectory() as t:
    obj, raw = t + '/c.o', t + '/c.bin'
    subprocess.run(['llvm-mc', '-triple=powerpc64-unknown-linux-gnu', '-filetype=obj',
        f'--defsym=CAVE={CAVE:#x}', f'--defsym=VARS={VARS:#x}', here + '/cave.s', '-o', obj], check=True)
    rel = subprocess.run(['llvm-objdump', '-r', obj], check=True, capture_output=True, text=True).stdout
    assert 'R_PPC' not in rel, rel
    subprocess.run(['llvm-objcopy', '-O', 'binary', '-j', '.text', obj, raw], check=True)
    code = open(raw, 'rb').read()
    sym = {p[2]: CAVE + int(p[0], 16) for p in (l.split() for l in
        subprocess.run(['llvm-nm', obj], check=True, capture_output=True, text=True).stdout.splitlines())}
assert sym['table'] == CAVE + len(code)
blob = code + table
blob += bytes(-len(blob) % 4)
assert CAVE + len(blob) <= CAVE_END and not any(d[0x682AE8:0x690000])
d[CAVE-BASE:CAVE-BASE+len(blob)] = blob
log.append((CAVE, blob.hex(), 'added code and script patch table (cave.s)'))

# --- overlay (C code) ---
OVL = (CAVE + len(blob) + 0x7F) & ~0x7F
GAME = dict(x_DrawRect=0x35B7F8, x_DrawQuad=0x35CB0C, x_DrawText=0x35C0C0, x_TextWidth=0x349318,
            x_ScrPlace=0x96BB4, x_ClientDObj=0x212938, x_TagPos=0x2A688, x_Milliseconds=0x1E339C,
            x_DrawNames=0x21F18, x_DrawHudElems=0x322E4, x_FrameEnd=0x35D8A0, x_FinishMove=0x7B0A0,
            x_KeyBindingNext=0x7D8F8,
            x_TakeAmmo=0x2BADA8, x_RapidPerk=0x2B0C28, x_RapidDivide=0x2B0C40, x_RapidSkip=0x2B0CB8,
            x_AutoNext=0x2B746C, x_BurstPause=0x2B0D34, x_BurstSkip=0x2B0DA8,
            x_RecoilPerk=0x2BEFC8, x_RecoilNext=0x2BEFFC)
OPT = dict(rapid=14, recoil=15, ammo=16)     # menu positions (enum in overlay.c, checked there)
GAME.update({f'opt_{k}': STATE + 4 + v for k, v in OPT.items()})
with tempfile.TemporaryDirectory() as t:
    T = '--target=powerpc64-unknown-linux-gnu'
    subprocess.run(['clang', T, '-mabi=elfv2', '-mcpu=970', '-mno-altivec', '-O2', '-Wall', '-Werror',
        '-std=c11', '-ffreestanding', '-fno-builtin', '-fno-pic', '-fno-math-errno', '-ffp-contract=fast',
        '-fno-jump-tables', '-fno-stack-protector', '-fno-asynchronous-unwind-tables',
        f'-DSTATE={STATE:#x}u', *(f'-DOPT_{k.upper()}={v}' for k, v in OPT.items()), '-c', here + '/overlay.c', '-o', t + '/o.o'], check=True)
    subprocess.run(['clang', T, '-mabi=elfv2', '-c', here + '/stubs.s', '-o', t + '/s.o'], check=True)
    open(t + '/l.ld', 'w').write(''.join(f'{k} = {v:#x};\n' for k, v in GAME.items()) + f"""
SECTIONS {{ . = {OVL:#x};
  .text : {{ *s.o(.text) *(.text .text.*) *(.rodata .rodata.*) *(.data.rel.ro .data.rel.ro.*) }}
  .got : {{ *(.got .toc) }}
  .bad : {{ *(.data .data.* .sdata .bss .bss.* COMMON) }}
  /DISCARD/ : {{ *(.comment .note* .eh_frame* .gnu*) }} }}
ASSERT(SIZEOF(.bad) == 0, "writable data in overlay")""")
    subprocess.run(['ld.lld', '-static', '--no-dynamic-linker', '-z', 'norelro', '--defsym=ignored=0', '-T', t + '/l.ld',
                    t + '/s.o', t + '/o.o', '-e', 'h_esp', '-o', t + '/o.elf'], check=True)
    subprocess.run(['llvm-objcopy', '-O', 'binary', t + '/o.elf', t + '/o.bin'], check=True)
    ov = open(t + '/o.bin', 'rb').read()
    ov += bytes(-len(ov) % 4)
    for l in subprocess.run(['llvm-nm', t + '/o.elf'], check=True, capture_output=True, text=True).stdout.splitlines():
        p = l.split()
        if len(p) == 3: sym[p[2]] = int(p[0], 16)
    if os.environ.get('KEEP'): os.replace(t + '/o.elf', os.environ['KEEP'])
assert OVL + len(ov) <= CAVE_END, 'overlay too large'
d[OVL-BASE:OVL-BASE+len(ov)] = ov
log.append((OVL, ov.hex(), 'overlay: ESP, aimbot, menu, HUD panel, watermark (overlay.c, stubs.s)'))

# --- program headers ---
def hdr(off, old, new, why):
    assert struct.unpack_from('>Q', d, off)[0] == old, hex(off)
    struct.pack_into('>Q', d, off, new)
    log.append((BASE + off, f'{new:016x}', why))
hdr(64 + 32, 0x682AE8, 0x690000, 'text segment file size: include the added code')
hdr(64 + 40, 0x682AE8, 0x690000, 'text segment memory size')
hdr(64 + 56 + 40, 0x1F0C318, MEM_END - 0x6A0000, 'data segment memory size: turret pool + variables')

# --- patches kept from the first build ---
patch(0x1A5E14, 0x41820024, 0x48000024, 'any player may use a sentry')
patch(0x308874, 0x41860010, 0x48000010, 'sentry: no slope limit')
patch(0x308990, 0x4082000C, 0x4800000C, 'sentry: no base clearance check')

# --- hooks ---
patch(0x13FC58, 0x82BF010C, bl(0x13FC58, sym['hook_damage']), 'switchable god mode, invincible sentries')
patch(0x12FF14, 0x3C600000, bl(0x12FF14, sym['hook_think']), 'L3+R3: toggle god mode / kill')
patch(0x239A40, 0x83DF0014, bl(0x239A40, sym['hook_script']), 'script patches: turret limit, credits')

patch(0x22E20, 0x4BFFF0F9, bl(0x22E20, sym['h_esp']), 'draw enemy overlay')
patch(0x22EF8, 0x4800F3ED, bl(0x22EF8, sym['h_hud']), 'draw status panel and menu')
patch(0x85748, 0x482D8159, bl(0x85748, sym['h_frame']), 'draw watermark')
patch(0x7D4D8, 0x4BFFDBC9, bl(0x7D4D8, sym['h_input']), 'aimbot')
patch(0x7D8F4, 0xF821FF71, b(0x7D8F4, sym['h_key']), 'menu buttons')

# --- weapon settings, switchable in the menu ---
patch(0x2BADA4, 0xF821FF71, b(0x2BADA4, sym['h_ammo']), 'unlimited ammo')
patch(0x2B0C24, 0x41820094, b(0x2B0C24, sym['h_rapid']), 'rapid fire')
patch(0x2B7468, 0x30840001, b(0x2B7468, sym['h_auto']), 'rapid fire: full auto')
patch(0x2B0D30, 0x41800078, b(0x2B0D30, sym['h_burst']), 'rapid fire: no burst cooldown')
patch(0x2BEFC4, 0x41820038, b(0x2BEFC4, sym['h_recoil']), 'no recoil')

# --- turret pool: 32 -> 56 entries at a new address ---
patch(0x19F7F0, 0x3C600169, 0x3C600000 | hi(POOL), 'pool address (init)')
patch(0x19F7F4, 0x38C00004, 0x38C00000 | POOL_N // 8, 'pool size (init, groups of 8)')
patch(0x19F7FC, 0x306337E0, 0x30630000 | lo(POOL), 'pool address (init)')
patch(0x1A6278, 0x3C600169, 0x3C600000 | hi(POOL), 'pool address (free slot check)')
patch(0x1A6280, 0x306337E0, 0x30630000 | lo(POOL), 'pool address (free slot check)')
patch(0x1A62A8, 0x2C060020, 0x2C060000 | POOL_N, 'pool size (free slot check)')
patch(0x1A6310, 0x3C800169, 0x3C800000 | hi(POOL), 'pool address (spawn)')
patch(0x1A6330, 0x308437E0, 0x30840000 | lo(POOL), 'pool address (spawn)')
patch(0x1A634C, 0x2C030020, 0x2C030000 | POOL_N, 'pool size (spawn)')
patch(0x1A6354, 0x2C030020, 0x2C030000 | POOL_N, 'pool size (spawn)')
patch(0x1A6368, 0x38A00020, 0x38A00000 | POOL_N, 'pool size (error text)')
patch(0x199F1C, 0x281E0020, 0x281E0000 | POOL_N, 'pool size (save check)')
patch(0x19A89C, 0x28030020, 0x28030000 | POOL_N, 'pool size (load check)')

open(dst, 'wb').write(d)
with open(r2, 'w') as f:
    f.write('# MW3 BLES01431 1.24 default.elf, extended Spec Ops build. Apply to the clean file:\n'
            '#   r2 -n -w -q -i mw3_specops_patches.r2 default.elf\n'
            '# -n = raw file, so addresses are FILE OFFSETS (virtual address - 0x10000).\n')
    for va, h, why in log:
        f.write(f'# {va:#x}: {why}\n')
        for i in range(0, len(h), 512): f.write(f'wx {h[i:i+512]} @ {va - BASE + i // 2:#x}\n')
print(f'overlay {OVL:#x}-{OVL+len(ov):#x}, free {CAVE_END-OVL-len(ov)} bytes')
print(f'cave {CAVE:#x}-{CAVE+len(blob):#x}, {len(S)} script words, {len(log)} writes')
print({k: hex(v) for k, v in sym.items() if k.startswith(('hook', 'h_')) or k == 'table'})
print(hashlib.sha256(d).hexdigest())
