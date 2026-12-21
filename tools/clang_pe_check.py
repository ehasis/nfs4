"""Checks the header of the exe against spec R08b (D22, D26) and spec R09b (D22, x86-64): what the link must give, read
from the exe and from lld's map (linked.map in the same folder). x86-64 only since spec R09c.

    python -I tools/clang_pe_check.py [build/sdl/nfs4_static.exe]

Checks: x86-64 (PE32+), base 0x140000000 without high-entropy VA, no relocations (no .reloc nor base relocation directory, RELOCS_STRIPPED), no
DYNAMIC_BASE nor NX_COMPAT, GUI subsystem, stack and heap 1 MB / 64 KB, time stamp 0, no debug directory, no symbol
table; the data block (nfs4_data_org) with the low 8 bits of 0x58f000; the entry point in the CRT and the CRT
calling the game's main (and no WinMain linked); no absolute path of the tree or of the toolchain in the file
(strings like "X:/..." or "X:\\..."). Prints the
sections and the imported DLLs. Exit code 0 when every check passes.
"""
import argparse
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from pe_image import PE  # noqa: E402

ORIG_DATA = 0x58f000
MAPSYM = re.compile(r'^([0-9a-f]{8}) ([0-9a-f]{8}) +\d+ {10,}(\S+)$')
PATHS = re.compile(rb'[A-Za-z]:[\\/][\x20-\x7e]{2,}')


def map_symbols(path):
    syms = {}
    with open(path, encoding='latin-1') as fp:
        for line in fp:
            m = MAPSYM.match(line.rstrip('\n'))
            if m:
                syms.setdefault(m.group(3), int(m.group(1), 16))
    return syms


def imports(pe):
    rva, size = pe.dir(1)
    dlls = []
    i = 0
    while True:
        desc = pe.read_rva(rva + 20 * i, 20)
        name = struct.unpack_from('<I', desc, 12)[0]
        if name == 0:
            break
        s = pe.read_rva(name, 64)
        dlls.append(s[:s.index(b'\0')].decode('latin-1'))
        i += 1
    return dlls


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('exe', nargs='?', default=os.path.join(ROOT, 'build', 'sdl', 'nfs4_static.exe'))
    args = ap.parse_args()
    data = open(args.exe, 'rb').read()
    pe = PE(bytearray(data))
    o = pe.opt
    fails = []

    def check(ok, what):
        print('%-4s %s' % ('ok' if ok else 'FAIL', what))
        if not ok:
            fails.append(what)

    machine, _, stamp, symptr, nsyms, _, chars = struct.unpack_from('<HHIIIHH', data, pe.pe + 4)
    subsys, dllch = struct.unpack_from('<HH', data, o + 68)
    sres, scom, hres, hcom = struct.unpack_from('<QQQQ', data, o + 72)
    check(machine == 0x8664 and pe.plus, 'machine x86-64, PE32+ (%#x)' % machine)
    check(pe.base == 0x140000000, 'image base 0x140000000 (%#x)' % pe.base)
    check(not dllch & 0x20, 'no HIGH_ENTROPY_VA (DllCharacteristics %#x)' % dllch)
    check(pe.dir(5) == (0, 0) and not any(s['name'] == '.reloc' for s in pe.secs) and chars & 1,
          'no relocations (directory %s, characteristics %#x)' % (pe.dir(5), chars))
    check(not dllch & 0x40, 'no DYNAMIC_BASE (DllCharacteristics %#x)' % dllch)
    check(not dllch & 0x100, 'no NX_COMPAT')
    check(subsys == 2, 'GUI subsystem (%d)' % subsys)
    check((sres, scom) == (0x100000, 0x10000), 'stack 1 MB / 64 KB (%#x / %#x)' % (sres, scom))
    check((hres, hcom) == (0x100000, 0x10000), 'heap 1 MB / 64 KB (%#x / %#x)' % (hres, hcom))
    check(stamp == 0, 'time stamp 0 (%#x)' % stamp)
    check(pe.dir(6) == (0, 0), 'no debug directory %s' % (pe.dir(6),))
    check(symptr == 0 and nsyms == 0, 'no symbol table (%#x, %d)' % (symptr, nsyms))

    syms = map_symbols(os.path.join(os.path.dirname(args.exe), 'linked.map'))
    org = syms.get('nfs4_data_org')
    check(org is not None and (pe.base + org) & 0xff == ORIG_DATA & 0xff,
          'data block nfs4_data_org at %s, low 8 bits as 0x%x' % (hex(pe.base + org) if org else None, ORIG_DATA))
    # spec A05: the block is .bss, its 4.3 MB of zeros out of the file
    raw = sum(s['rs'] for s in pe.secs if s['name'] == '.data')
    check(raw < 0x100000, '.data under 1 MB in the file (%#x)' % raw)
    entry = pe.entry
    crt = syms.get('__tmainCRTStartup')
    main_rva = syms.get('main')
    ent_names = [n for n, a in syms.items() if a == entry]
    check(any('CRTStartup' in n for n in ent_names), 'entry point %#x in the CRT (%s)' % (entry, ', '.join(ent_names)))
    calls = False
    if crt is not None and main_rva is not None:
        code = pe.read_rva(crt, 0x400)
        for i in range(len(code) - 5):
            if code[i] == 0xe8 and crt + i + 5 + struct.unpack_from('<i', code, i + 1)[0] == main_rva:
                calls = True
                break
    check(calls, '__tmainCRTStartup calls main (%s)' % (hex(pe.base + main_rva) if main_rva else None))
    check('WinMain' not in syms, 'no WinMain linked')

    own = set(PATHS.findall(data))
    root = ROOT.replace('\\', '/').encode()
    tree = [p for p in own if root.lower() in p.replace(b'\\', b'/').lower() or b'llvm-mingw' in p.lower()]
    check(not tree, 'no path of the tree or of the toolchain (%d)' % len(tree))
    for p in sorted(own)[:20]:
        print('     path string: %s' % p.decode('latin-1'))

    print('sections:')
    for s in pe.secs:
        print('     %-8s VA %#08x size %#08x raw %#08x' % (s['name'], pe.base + s['va'], s['vs'], s['rs']))
    print('imports: %s' % ', '.join(imports(pe)))
    print('clang_pe_check: %s' % ('OK' if not fails else '%d check(s) failed' % len(fails)))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
