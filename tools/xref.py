#!/usr/bin/env python3
"""Who uses this address, string or function? For stripped PS3 executables.

    python3 tools/xref.py work/default.elf player_damageMultiplier 0x2bada4

PowerPC loads a 32-bit address in two halves (lis + addi/addic/ori, or lis + a load/store with an
offset), so the full address never appears in the file. This follows the halves through each function
and prints every place where they add up to the address you asked for, plus all direct calls (bl)."""
import bisect, re, struct, sys

def segments(d):
    phoff, = struct.unpack_from('>Q', d, 32)
    n, = struct.unpack_from('>H', d, 56)
    for i in range(n):
        t, fl, off, va, _, size, _, _ = struct.unpack_from('>IIQQQQQQ', d, phoff + i * 56)
        if t == 1 and size: yield fl, off, va, size

def index(words, base):
    s16 = lambda x: x - 0x10000 if x & 0x8000 else x
    refs, calls, starts, reg = {}, {}, set(), {}
    for n, i in enumerate(words):
        a = base + n * 4
        op, rt, ra, im = i >> 26, i >> 21 & 31, i >> 16 & 31, i & 0xffff
        if op == 62 and i & 3 == 1 and ra == rt == 1:             # stdu r1,-N(r1): a function starts
            reg = {}; starts.add(a)
        if op == 15 and ra == 0: reg[rt] = im << 16; continue     # lis
        if op in (12, 13, 14) and ra in reg and ra:               # addic, addic., addi
            reg[rt] = v = reg[ra] + s16(im) & 0xffffffff; refs.setdefault(v, []).append(a); continue
        if op == 24 and rt in reg:                                # ori
            reg[ra] = v = reg[rt] | im
            if im: refs.setdefault(v, []).append(a)
            continue
        if 32 <= op <= 55 and ra in reg and ra:                   # loads and stores
            refs.setdefault(reg[ra] + s16(im) & 0xffffffff, []).append(a)
        if op == 18:                                              # b, bl
            li = i & 0x3fffffc; li -= (li & 0x2000000) << 1
            t = li if i & 2 else a + li
            calls.setdefault(t, []).append(a)
            if i & 1:
                starts.add(t)
                for r in (0, *range(3, 13)): reg.pop(r, None)     # the call may change these
            continue
        if 32 <= op <= 35 or 40 <= op <= 43 or op in (7, 8, 12, 13, 14, 58): reg.pop(rt, None)
        elif 20 <= op <= 30: reg.pop(ra, None)
        elif op == 31: reg.pop(rt, None); reg.pop(ra, None)
    return refs, calls, sorted(starts)

def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    d = open(sys.argv[1], 'rb').read()
    segs = list(segments(d))
    _, off, base, size = next(s for s in segs if s[0] & 1)
    refs, calls, starts = index(struct.unpack_from(f'>{size // 4}I', d, off), base)
    def where(a):
        i = bisect.bisect_right(starts, a) - 1
        return f'{a:#x} in function {starts[i]:#x}' if i >= 0 else f'{a:#x}'
    for q in sys.argv[2:]:
        if q.startswith('0x'): targets = [int(q, 16)]
        else: targets = [m.start() + 1 - o + va for _, o, va, sz in segs
                         for m in re.compile(rb'\0' + re.escape(q.encode()) + rb'\0').finditer(d, o, o + sz)]
        if not targets: print(f'{q}: not found')
        for t in targets:
            print(f'{q} ({t:#x})' if not q.startswith('0x') else q)
            for a in refs.get(t, []): print('   used at  ', where(a))
            for a in calls.get(t, []): print('   called at', where(a))
            if t not in refs and t not in calls: print('   no direct use found')
main()
