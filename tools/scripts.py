#!/usr/bin/env python3
"""Extract compiled game scripts (GSC bytecode) from your own .ff files, read-only.

    python3 tools/scripts.py work/scripts patch_survival.ff common_survival.ff

Writes <fastfile>__<script>.bc (bytecode) and .stk (names and strings, unpacked)."""
import os, re, struct, sys, zlib

def unpack(b):
    """Fastfile -> zone: after the signed header, blocks of u16 length + raw deflate data."""
    o, out = b.index(b'IWffS100') + 0x20000, []
    while o + 2 <= len(b):
        n, = struct.unpack_from('>H', b, o); o += 2
        if n == 1: break
        n = n or 0x10000
        out.append(zlib.decompressobj(-15).decompress(b[o:o + n])); o += n
    return b''.join(out)

def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    dst = sys.argv[1]; os.makedirs(dst, exist_ok=True)
    head = re.compile(rb'\xff{4}(....)(....)(....)\xff{8}([\x21-\x7e]{1,80})\0', re.S)
    for ff in sys.argv[2:]:
        zone, n = unpack(open(ff, 'rb').read()), 0
        for m in head.finditer(zone):
            clen, length, blen = (struct.unpack('>I', m[i])[0] for i in (1, 2, 3))
            if not (0 < clen < 0x200000 and 0 < length < 0x400000 and 0 < blen < 0x400000): continue
            o = m.end()
            try: stk = zlib.decompress(zone[o:o + clen])
            except zlib.error: continue
            name = os.path.splitext(os.path.basename(ff))[0] + '__' + re.sub(r'[^\w.-]', '~', m[4].decode())
            open(os.path.join(dst, name + '.stk'), 'wb').write(stk)
            open(os.path.join(dst, name + '.bc'), 'wb').write(zone[o + clen:o + clen + blen]); n += 1
        print(f'{ff}: {n} scripts')
main()
