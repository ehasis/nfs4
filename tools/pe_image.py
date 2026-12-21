"""PE images and link maps, shared by the build tools (spec A03, T01: taken from the retired stage 1
tools/mkstatic.py and tools/mkstatic2.py, stage 2, without changes).

  PE(data)             sections, data directories and imports of a PE image (data: a bytearray to edit in place)
  align(x, a)          x rounded up to a multiple of a
  read_map(path)       ({symbol: address}, end of the highest segment) of a link map
  read_map_full(path)  ([(address, symbol, module)], [(segment, class, group, address, size)]) of a link map
  Link maps: lld's (-Map, linked.map of tools/build.sh, spec R08b D28). lld writes RVAs: they come back as
  addresses (+ image base, fixed by D22: 0x140000000 on x86-64, 0x400000 in the i686 build until spec R09c). Until
  spec R08c also Open Watcom's wlink maps. Since spec R10a also lld's ELF map (the Linux build, a PIE: its VMAs
  are offsets, and the base passed in is the one of the run).
  undecorate(sym)      the C name of a symbol (_main -> main, name@8 -> name; fseek_ -> fseek, Watcom's)

Used by tools/gen_rsrc.py, clang_pe_check.py, pe_cmp.py and headless_run.py.
"""
import os
import re
import struct

MAP_HI0 = 0xa3b000      # read_map: lowest value of the segment end (the end of the nfs4.exe image)


def align(x, a):
    return (x + a - 1) // a * a


LLD_BASE = 0x140000000  # the image base of the link (D22 of spec R08b, of spec R09b on x86-64): lld's map gives RVAs
LLD_OUT = re.compile(r'^([0-9a-f]{8}) ([0-9a-f]{8}) +(\d+) (\S+)$')                 # output section
LLD_IN = re.compile(r'^([0-9a-f]{8}) ([0-9a-f]{8}) +(\d+) {9}(\S.*):\(([^)]*)\)$')  # input section
LLD_SYM = re.compile(r'^([0-9a-f]{8}) ([0-9a-f]{8}) +(\d+) {17}(\S+)$')              # symbol
# the ELF map of lld (the Linux build, spec R10a T07): VMA, LMA, size and alignment, right-aligned, then the same
# indents; the PIE's VMAs are offsets from the load base, which the run logs (headless.c: 'image base')
ELF_OUT = re.compile(r'^ *([0-9a-f]+) +[0-9a-f]+ +([0-9a-f]+) +(\d+) (\S+)$')
ELF_IN = re.compile(r'^ *([0-9a-f]+) +[0-9a-f]+ +([0-9a-f]+) +(\d+) {9}(\S.*):\(([^)]*)\)$')
ELF_SYM = re.compile(r'^ *([0-9a-f]+) +[0-9a-f]+ +([0-9a-f]+) +(\d+) {17}(\S+)$')


def map_kind(path):
    """'coff' (lld's map of a PE), 'elf' (of an ELF, the Linux build) or None"""
    with open(path, errors='ignore') as f:
        head = f.readline().split()
    if head[:3] == ['Address', 'Size', 'Align']:
        return 'coff'
    if head[:4] == ['VMA', 'LMA', 'Size', 'Align']:
        return 'elf'
    return None


def is_lld_map(path):
    return map_kind(path) is not None


def read_map_full(path, base=LLD_BASE):
    """symbols [(address, name, module)] in map order (each name once per module) and segments [(name, class,
    group, address, size)]: the output sections (class and group '') and the input sections, named
    '<module>:(<section>)' with class 'in'."""
    syms, segs = [], []
    if not is_lld_map(path):
        raise SystemExit(f'{path}: not a map of lld (the wlink maps went with spec R08c)')
    mod, seen = None, set()
    sym_re, in_re, out_re = (ELF_SYM, ELF_IN, ELF_OUT) if map_kind(path) == 'elf' else (LLD_SYM, LLD_IN, LLD_OUT)
    for ln in open(path, errors='ignore'):
        ln = ln.rstrip('\n')
        m = sym_re.match(ln)
        if m:
            k = (int(m.group(1), 16), m.group(4), mod)
            if k not in seen:
                seen.add(k)
                syms.append((base + k[0], k[1], mod))
            continue
        m = in_re.match(ln)
        if m:
            mod = m.group(4)
            segs.append((f'{mod}:({m.group(5)})', 'in', '', base + int(m.group(1), 16), int(m.group(2), 16)))
            continue
        m = out_re.match(ln)
        if m:
            mod = None
            segs.append((m.group(4), '', '', base + int(m.group(1), 16), int(m.group(2), 16)))
    return syms, segs


def read_map(path):
    """({symbol: address}, end of the highest segment, at least MAP_HI0); the first address of a name wins"""
    full, segs = read_map_full(path)
    syms = {}
    for a, nm, _ in full:
        syms.setdefault(nm, a)
    hi = max([MAP_HI0] + [a + n for _, cls, _, a, n in segs if cls != 'in'])
    return syms, hi


def map_functions(path, base=LLD_BASE):
    """public and static symbols of a link map, sorted: [(address, name)] (for dumps: name+offset); base: the image
    base of the link (0x140000000 for the x86-64 builds, spec R09b)"""
    if not path or not os.path.exists(path) or not is_lld_map(path):
        return []                       # a dump goes on without names (a wlink map: a build of before spec R08c)
    return sorted({(a, nm) for a, nm, _ in read_map_full(path, base)[0]})


def undecorate(sym):
    s = re.sub(r'@\d+$', '', sym)
    if s.endswith('_') and not s.startswith('_'):
        return s[:-1]
    if s.startswith('_') and not s.startswith('__'):
        return s[1:]
    return s


class PE:
    def __init__(self, data):
        self.d = data
        self.pe = struct.unpack_from('<I', data, 0x3c)[0]
        self.nsec = struct.unpack_from('<H', data, self.pe + 6)[0]
        self.opt = self.pe + 24
        osz = struct.unpack_from('<H', data, self.pe + 20)[0]
        self.plus = struct.unpack_from('<H', data, self.opt)[0] == 0x20b     # PE32+ (x86-64, spec R09c)
        if self.plus:
            self.base, self.salign, self.falign = struct.unpack_from('<QII', data, self.opt + 24)
            self.dd = self.opt + 112
        else:
            self.base, self.salign, self.falign = struct.unpack_from('<III', data, self.opt + 28)
            self.dd = self.opt + 96
        self.entry = struct.unpack_from('<I', data, self.opt + 16)[0]
        self.ndirs = struct.unpack_from('<I', data, self.dd - 4)[0]
        self.sh = self.opt + osz
        self.secs = []
        for i in range(self.nsec):
            o = self.sh + 40 * i
            name = data[o:o + 8].rstrip(b'\0').decode()
            vs, va, rs, rp, _, _, _, _, ch = struct.unpack_from('<IIIIIIHHI', data, o + 8)
            self.secs.append(dict(name=name, vs=vs, va=va, rs=rs, rp=rp, ch=ch))

    def dir(self, i):
        return struct.unpack_from('<II', self.d, self.dd + 8 * i)

    def set_dir(self, i, rva, size):
        struct.pack_into('<II', self.d, self.dd + 8 * i, rva, size)

    def end_rva(self):
        return max(align(s['va'] + max(s['vs'], s['rs']), self.salign) for s in self.secs)

    def read_rva(self, rva, n):
        for s in self.secs:
            if s['va'] <= rva < s['va'] + max(s['vs'], s['rs']):
                off = rva - s['va']
                if off >= s['rs']:
                    return b'\0' * n
                k = min(n, s['rs'] - off)       # past the raw data of the section: zero (as loaded)
                return bytes(self.d[s['rp'] + off:s['rp'] + off + k]) + b'\0' * (n - k)
        raise ValueError(f'rva {rva:#x} not in any section')

    def import_descs(self):
        rva, _ = self.dir(1)
        out = []
        while True:
            dsc = self.read_rva(rva + 20 * len(out), 20)
            if dsc == b'\0' * 20:
                return out
            out.append(dsc)
