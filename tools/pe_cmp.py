"""Compare two PE files section by section (stage 3d-2 checks: the static exe before/after a conversion).

usage: python -I tools/pe_cmp.py <a.exe> <b.exe> [map of b]

Prints the header fields and sections that differ; for differing code, the first differing addresses and, with
the map, the function they are in.
"""
import bisect
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe_image import PE  # noqa: E402


def funcs(mapf):
    rows = []
    for ln in open(mapf, errors='ignore'):
        m = re.match(r'^([0-9a-f]{8})[*+]?\s+(\S+)\s*$', ln)
        if m:
            rows.append((int(m.group(1), 16), m.group(2)))
    rows.sort()
    return rows


def main():
    a = PE(bytearray(open(sys.argv[1], 'rb').read()))
    b = PE(bytearray(open(sys.argv[2], 'rb').read()))
    rows = funcs(sys.argv[3]) if len(sys.argv) > 3 else []
    keys = [r[0] for r in rows]
    same = True
    for name, off, n in (('header', 0, 0x400),):
        x, y = a.d[off:off + n], b.d[off:off + n]
        if x != y:
            same = False
            diffs = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
            print(f'{name}: {len(diffs)} bytes differ, first at {diffs[:8]}')
    for sa, sb in zip(a.secs, b.secs):
        if (sa['name'], sa['va'], sa['vs']) != (sb['name'], sb['va'], sb['vs']):
            print(f'section {sa["name"]} {sa["va"]:#x}+{sa["vs"]:#x} vs {sb["name"]} {sb["va"]:#x}+{sb["vs"]:#x}')
            same = False
        x = a.d[sa['rp']:sa['rp'] + sa['rs']]
        y = b.d[sb['rp']:sb['rp'] + sb['rs']]
        if x != y:
            same = False
            diffs = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
            print(f'section {sa["name"]}: {len(diffs)} bytes differ (sizes {len(x):#x}/{len(y):#x})')
            seen = []
            for i in diffs:
                va = b.base + sb['va'] + i
                k = bisect.bisect_right(keys, va) - 1
                f = rows[k][1] if k >= 0 else '?'
                if f not in seen:
                    seen.append(f)
                if len(seen) > 10:
                    break
            if rows:
                print('  in: ' + ', '.join(seen))
    print('identical' if same and len(a.d) == len(b.d) else 'DIFFERENT')


if __name__ == '__main__':
    main()
