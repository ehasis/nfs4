"""Lists the exported names of a PE (DLL). Usage: python -I tools/pe_exports.py <file>"""
import struct
import sys


def exports(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = pe + 24
    osz = struct.unpack_from('<H', d, pe + 20)[0]
    secs = [struct.unpack_from('<8sIIII', d, opt + osz + i * 40) for i in range(nsec)]

    def off(rva):
        for _, vs, va, rs, ro in secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + ro
        raise ValueError(hex(rva))

    plus = struct.unpack_from('<H', d, opt)[0] == 0x20b          # PE32+ (x86-64): the directories 16 bytes later
    erva = struct.unpack_from('<I', d, opt + (112 if plus else 96))[0]
    if erva == 0:
        return []
    e = off(erva)
    n = struct.unpack_from('<I', d, e + 24)[0]
    names = off(struct.unpack_from('<I', d, e + 32)[0])
    out = []
    for i in range(n):
        s = off(struct.unpack_from('<I', d, names + 4 * i)[0])
        out.append(d[s:d.index(b'\0', s)].decode())
    return out


if __name__ == '__main__':
    for name in exports(sys.argv[1]):
        print(name)
