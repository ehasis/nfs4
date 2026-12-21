"""Which SilentPatchNFS90s fixes would apply to an exe: searches the byte patterns the ASI looks for in NFS4
(source/SilentPatchNFS90s.cpp, OnInitializeHook, branch main) in the exe's image, and checks the imports it
redirects through the IAT. A pattern applies only with exactly one match in the module (get_pattern of
hook::txn throws otherwise, and TXN_CATCH skips the fix without a word).

Also says which INI the ASI's affinity reads: <exe stem>.ini next to the exe, section [<exe stem>],
SingleProcAffinity != 0 and SilentPatchAffinity != 0 (default on).

usage: python -I tools/debug/sp_patterns.py <exe> [<exe> ...]"""
import os
import re
import struct
import sys

PATTERNS = [   # (fix, pattern, offset of the patched spot)
    ('affinity: stream thread pinned (else the CreateThread IAT fallback)',
     '50 31 DB 89 48 54 6A FF B9 01 00 00 00 B8 ? ? ? ? E8 ? ? ? ? 85 C0', 14),
    ('mouse jitter in menus (je -> jge)', '83 7D F4 00 0F 84 ? ? ? ? 89 1D', 5),
    ('DirectInput Poll: positive HRESULT is success', '8B 7D F4 85 FF 74 ? 81 7D F4 1E 00 07 80', 0),
    ('Alt+F4', 'B8 01 00 00 00 5F 5E 5B C2 18 00', 0),
    ('Ctrl+V paste (wndproc pointer)', 'B9 0B 00 00 00 BE ? ? ? ? A1 ? ? ? ? 8B 15 ? ? ? ? 31 FF', 6),
]


def to_re(p):
    return re.compile(b''.join(b'.' if t == '?' else re.escape(bytes([int(t, 16)])) for t in p.split()), re.S)


def image(path):
    """the exe mapped as an image (sections at their RVAs), the image base and the import names"""
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, optsz = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    opt = pe + 24
    base, imgsz = struct.unpack_from('<I', d, opt + 28)[0], struct.unpack_from('<I', d, opt + 56)[0]
    img = bytearray(imgsz)
    secs = []
    for i in range(nsec):
        s = pe + 24 + optsz + 40 * i
        name = d[s:s + 8].rstrip(b'\0').decode('latin1')
        vsz, va, rsz, raw, chars = struct.unpack_from('<IIII', d, s + 8) + (struct.unpack_from('<I', d, s + 36)[0],)
        n = min(rsz, vsz or rsz)
        if raw:     # the Watcom .bss has SizeOfRawData with RawPtr 0: zeros in memory, no bytes in the file
            img[va:va + n] = d[raw:raw + n]
        secs.append((name, va, max(vsz, rsz), chars))
    imp_rva = struct.unpack_from('<I', d, opt + 104)[0]
    imports = {}
    i = imp_rva
    while imp_rva and struct.unpack_from('<I', img, i + 12)[0]:
        ilt, _, _, name_rva, iat = struct.unpack_from('<IIIII', img, i)
        dll = img[name_rva:img.index(b'\0', name_rva)].decode('latin1').lower()
        j = ilt or iat
        while True:
            e = struct.unpack_from('<I', img, j)[0]
            if not e:
                break
            if not e & 0x80000000:
                imports.setdefault(dll, set()).add(img[e + 2:img.index(b'\0', e + 2)].decode('latin1'))
            j += 4
        i += 20
    return img, base, secs, imports


def main():
    for path in sys.argv[1:]:
        img, base, secs, imports = image(path)
        print(f'== {path}')
        for fix, pat, off in PATTERNS:
            hits = [m.start() for m in to_re(pat).finditer(img)]
            where = ', '.join(f'{base + h + off:#x}' + ''.join(f' ({n})' for n, va, sz, _ in secs if va <= h < va + sz)
                              for h in hits[:4])
            verdict = 'APPLIES' if len(hits) == 1 else 'skipped'
            print(f'  {verdict:8} {len(hits)} match(es)  {fix}' + (f'  [{where}]' if hits else ''))
        k32, u32 = imports.get('kernel32.dll', set()), imports.get('user32.dll', set())
        print(f'  IAT: keybd_event {"yes" if "keybd_event" in u32 else "NO"} (Lock keys fix), '
              f'CreateThread {"yes" if "CreateThread" in k32 else "NO"} (affinity fallback), '
              f'GetCommandLineA {"yes" if "GetCommandLineA" in k32 else "no (export patched instead)"} (init trigger), '
              f'DINPUT.dll {"yes" if "dinput.dll" in imports else "NO (ASI loader not loaded)"}')
        stem = os.path.splitext(os.path.basename(path))[0]
        print(f'  affinity INI: {stem}.ini, section [{stem}]')


main()
