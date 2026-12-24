"""The data of the running game by name (spec A14): what an expression such as g_cars[0].pos names, in the memory of a
headless build, from the tables of symbols/, the headers of src/include/data and the linked.map of the build.

    data = Data(map_path)
    data.read(memory, 'g_car_ptrs_all[2]->perf')        memory(address, size) -> bytes
    address, raw = data.encode(memory, 'g_lap_count', 5)

Expressions: a name (or an old one of the column aliases of datasyms.tsv, or 0x<address> with a type), then any of
[i], .field and ->field (the two are the same: a pointer is followed by itself), then, after a blank, "as <type>":
    g_track     g_cars[0].pos[1]     g_menu_current_screen->name     g_cam_active[0][0] as int[90]
A name of a single value takes an index too, as (&name)[i] in C.

Where things are (src/include/ptr64.h has the whole story): the data block nfs4_data_org keeps the layout of the
original; the pointer of a word of the block is in the mirror nfs4_data_ptr, at twice its offset; an object with pointers
has its i686 body and then a block with its pointers; the ones that were in the data block are nfs4_obj_<name>.
The tables are those of this source tree: an executable of another version is read with them too.
"""
import bisect
import difflib
import math
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import data_ptr64  # noqa: E402
import datasyms  # noqa: E402
import merge_types  # noqa: E402
from pe_image import read_map_full  # noqa: E402

FMT = {'int': 'i', 'uint': 'I', 'short': 'h', 'ushort': 'H', 'char': 'b', 'uchar': 'B', 'byte': 'B', 'bool': 'B',
       'float': 'f', 'double': 'd', 'longlong': 'q', 'ulonglong': 'Q', 'undefined1': 'B', 'undefined2': 'H',
       'undefined4': 'I', 'undefined8': 'Q', 'schar': 'b'}
C_TYPES = {'signed char': 'schar', 'unsigned char': 'uchar', 'unsigned short': 'ushort', 'unsigned int': 'uint',
           'unsigned long long': 'ulonglong', 'long long': 'longlong', 'signed int': 'int', 'unsigned': 'uint',
           'intptr_t': 'longlong', 'uintptr_t': 'ulonglong'}
# what differs in the data block between two equal runs with the deterministic clock, found by comparing them in all the
# modes (spec A14 T08): (address in the original, size, step, count, why)
DIFFER = [
    (0x5cf3b0 + 0x10c, 0x34, 0x224, 41, 'g_dyn_bodies: the road quad of the TrackPos of a prop, which '
                                        'dynprop_init_body copies from a local that has none yet'),
    (0x5cea88, 4, 0, 1, 'g_audio_stream_info[2]: the music read ahead, taken while a file is being read; nobody uses it'),
    (0x68a22c, 0x2c, 0, 1, 'g_cardb_subdir_find_data: the dates of the files'),
    (0x825710, 0x104, 0, 1, 'g_ini_path: the folder of the run'),
    (0x8287a4, 0x14, 0, 1, 'a thread'),
    (0x9e6c50, 4, 0, 1, 'g_heap_arena_copy: the size of the memory'),
    (0x9e6ca4, 4, 0, 1, 'g_thread_main_id'),
    (0x9e6d14, 0x14, 0, 1, 'g_cbthread'),
    (0x9e6d3c, 0x14, 0, 1, 'g_timer_thread'),
    (0x9e94b0, 0x14, 0, 1, 'a thread'),
    (0x9e9514, 0x2c, 0, 1, 'g_thread_rec'),
]
MAX_ITEMS = 4096                        # of an array shown whole


class DataError(Exception):
    """an expression that names nothing, or a value that does not fit"""


class Ref:
    """a place in the game's memory: its address, its base type, how many '*', the dimensions left"""

    def __init__(self, addr, base, ptrs=0, dims=(), text=''):
        self.addr, self.base, self.ptrs, self.dims, self.text = addr, base, ptrs, tuple(dims), text

    def __repr__(self):
        return '<%s (%s) at 0x%x>' % (self.text, self.type(), self.addr)

    def type(self):
        return self.base + '*' * self.ptrs + ''.join('[%d]' % d for d in self.dims)


class Data:
    def __init__(self, map_path, base=None):
        syms, _ = read_map_full(map_path, **({'base': base} if base is not None else {}))
        self.syms = sorted({(a, n) for a, n, _ in syms if not n.startswith(('.', '$'))})
        self.addrs = [a for a, _ in self.syms]
        at = {}
        for a, n in self.syms:
            at.setdefault(n, a)
        self.at = at
        for need in ('nfs4_data_org', 'nfs4_data_ptr', 'nfs4_obj_g_cars'):
            if need not in at:
                raise DataError('%s: no symbol %s' % (map_path, need))
        self.org, self.mirror = at['nfs4_data_org'], at['nfs4_data_ptr']
        self.names, self.objs = data_ptr64.layout()[-2:]
        decl, fields = merge_types.load_merged()
        self.sizes = {k: v[0] for k, v in decl.items()}
        by = {}
        for _, _, r in fields:
            by.setdefault(r[0], []).append(r)
        self.fields = {s: sorted(((int(r[1], 16), r[2], r[3]) for r in by.get(s, [])), key=lambda f: f[0])
                       for s in self.sizes}
        self.p64 = merge_types.ptr64_layout(self.sizes, by)
        self.tdefs = {}
        for t, stars, n, dims in re.findall(r'^typedef ([\w ]+?) ?(\**)(\w+)((?:\[\w+\])*);',
                                            data_ptr64.rd(data_ptr64.GLOBALS_H), re.M):
            self.tdefs[n] = t + stars + dims
        self.rows = {r['name']: r for r in datasyms.load().values()}
        self.alias = {}
        for n, r in self.rows.items():
            for x in r['aliases'].split(','):
                if x and x not in self.names:
                    self.alias.setdefault(x, n)

    # ---- types ----
    def parse_type(self, t):
        """'Car *[16]', 'unsigned int', 'g_cars_t' -> (base, ptrs, dims)"""
        t = t.strip()
        m = re.fullmatch(r'(?:struct )?([A-Za-z_][\w ]*?)\s*((?:\*\s*)*)((?:\[\w+\]\s*)*)', t)
        if not m:
            raise DataError('not a type: %s' % t)
        base, ptrs = m.group(1), m.group(2).count('*')
        dims = [int(x, 0) for x in re.findall(r'\[(\w+)\]', m.group(3))]
        if base in self.tdefs:
            b, p, d = self.parse_type(self.tdefs[base])
            return b, p + ptrs, dims + d
        base = C_TYPES.get(base, base)
        if base == 'vec3':
            base, dims = 'float', dims + [3]
        if base == 'fnptr':
            base, ptrs = 'code', ptrs + 1
        if base not in FMT and base not in self.sizes and not (ptrs and re.fullmatch(r'\w+', base)):
            raise DataError('unknown type: %s' % t)
        return base, ptrs, dims

    def in_block(self, addr):
        return self.org <= addr < self.org + data_ptr64.SIZE

    def item_size(self, ref):
        """of one element of ref, without its dimensions: how far the next one is"""
        if ref.ptrs:
            return 8
        if ref.base in FMT:
            return struct.calcsize('<' + FMT[ref.base])
        info = self.p64.get(ref.base)
        # an object on its own has its pointers after it; inside the data block or inside another object it does not
        if info and not info['embedded'] and not self.in_block(ref.addr):
            return info['total']
        return self.sizes[ref.base]

    # ---- expressions ----
    def root(self, name):
        if name not in self.names:
            old = self.alias.get(name)
            if old is None:
                near = difflib.get_close_matches(name, list(self.names) + list(self.alias), 6, 0.6)
                part = [n for n in self.names if name.lower() in n.lower()][:6]
                raise DataError('no data called %s%s' % (name, '; near: ' + ', '.join(dict.fromkeys(near + part))
                                                         if near or part else ''))
            name = old
        kind, t, off, f, o = self.names[name]
        base, ptrs, dims = self.parse_type(t)
        if kind == 'ptr':
            if not ptrs and base not in ('longlong', 'ulonglong'):
                base, ptrs, dims = 'void', 1, []        # an int of the original that holds a pointer
            return Ref(self.mirror + 2 * off, base, ptrs, dims, name)
        if kind == 'data':
            return Ref(self.org + off, base, ptrs, dims, name)
        et, count, es, _ = self.objs[f.name]
        k, r = divmod(o, es)
        addr = self.at['nfs4_obj_' + f.name] + k * self.p64[et]['total']
        if r:
            slot = self.p64[et]['slots'].get(r)
            return Ref(addr + (slot if slot is not None and ptrs else r), base, ptrs, dims, name)
        if base == et and not dims and count and count - k > 1:
            dims = [count - k]                          # the first of an array of the original
        return Ref(addr, base, ptrs, dims, name)

    def follow(self, memory, ref):
        """the place a pointer points to"""
        if not ref.ptrs or ref.dims:
            raise DataError('%s is not a pointer (%s)' % (ref.text, ref.type()))
        p = struct.unpack('<Q', memory(ref.addr, 8))[0]
        if p == 0:
            raise DataError('%s is NULL' % ref.text)
        base = 'uchar' if ref.ptrs == 1 and ref.base not in FMT and ref.base not in self.sizes else ref.base
        return Ref(p, base, ref.ptrs - 1, (), ref.text)     # what a void * points to: bytes

    def index(self, memory, ref, i):
        text = '%s[%d]' % (ref.text, i)
        if ref.dims:
            if not 0 <= i < ref.dims[0]:
                raise DataError('%s: index out of range (%s)' % (text, ref.type()))
            step = self.item_size(ref) * math.prod(ref.dims[1:])
            return Ref(ref.addr + i * step, ref.base, ref.ptrs, ref.dims[1:], text)
        if ref.ptrs and not (ref.text in self.names and self.in_mirror_run(ref)):
            ref = self.follow(memory, ref)
        return Ref(ref.addr + i * self.item_size(ref), ref.base, ref.ptrs, (), text)

    def in_mirror_run(self, ref):
        """a pointer name of the block whose next words are pointers without a name: an array of pointers"""
        kind, _, off, f, _ = self.names[ref.text]
        return kind == 'ptr' and f.kind == 'ptr' and f.n is not None and int(f.n, 0) > 1

    def field(self, memory, ref, name):
        while ref.ptrs and not ref.dims:
            ref = self.follow(memory, ref)
        if ref.dims or ref.base not in self.sizes:
            raise DataError('%s is not a struct (%s)' % (ref.text, ref.type()))
        for off, t, n in self.fields[ref.base]:
            if n == name:
                return self.member(ref, off, t, n)
        names = [n for _, _, n in self.fields[ref.base]]
        near = difflib.get_close_matches(name, names, 5, 0.5) or names[:12]
        raise DataError('%s has no field %s; near: %s' % (ref.base, name, ', '.join(near)))

    def member(self, ref, off, t, n):
        base, ptrs, dims = self.parse_type(t)
        addr = ref.addr + off
        if ptrs:
            if self.in_block(addr):
                addr = self.mirror + 2 * (addr - self.org)
            else:
                addr = ref.addr + self.p64[ref.base]['slots'][off]
        return Ref(addr, base, ptrs, dims, ref.text + '.' + n)

    def resolve(self, memory, expr):
        m = re.fullmatch(r'\s*(\w+)((?:\s*(?:\[\s*\w+\s*\]|\.\s*\w+|->\s*\w+))*)\s*(?:\sas\s+(.+?))?\s*', expr)
        if not m:
            raise DataError('not an expression: %s' % expr)
        if re.fullmatch(r'0[xX][0-9a-fA-F]+', m.group(1)):
            if not m.group(3) or m.group(2):
                raise DataError('an address needs a type and nothing else: 0x... as Car')
            ref = Ref(int(m.group(1), 16), 'uchar', 0, (), m.group(1))
        else:
            ref = self.root(m.group(1))
        for idx, name in re.findall(r'\[\s*(\w+)\s*\]|(?:\.|->)\s*(\w+)', m.group(2)):
            if name:
                ref = self.field(memory, ref, name)
            else:
                try:
                    i = int(idx, 0)
                except ValueError:
                    raise DataError('not an index: %s' % idx) from None
                ref = self.index(memory, ref, i)
        if m.group(3):
            ref = Ref(ref.addr, *self.parse_type(m.group(3)), ref.text)
        return ref

    # ---- the state of the game, to compare two runs ----
    def parts(self, scope='all'):
        """[(address, size, step, count)]: count pieces of size bytes, one every step bytes: what two equal runs have
        equal. 'cars': the bodies of the 16 cars of g_cars; 'all': the data block but for DIFFER, and the bodies of its
        objects. No pointers: they are apart, and change from run to run"""
        out = []
        if scope == 'all':
            at = 0
            for off, size, step, count, _ in sorted(DIFFER):
                off -= data_ptr64.BASE
                out.append((self.org + at, off - at, 0, 1))
                if count > 1:                           # what is between two pieces left out
                    out.append((self.org + off + size, step - size, step, count - 1))
                at = off + step * (count - 1) + size
            out.append((self.org + at, data_ptr64.SIZE - at, 0, 1))
        for name, (et, count, es, _) in self.objs.items():
            if scope == 'all' or name == 'g_cars':
                out.append((self.at['nfs4_obj_' + name], es, self.p64[et]['total'], count or 1))
        return out

    def name_at(self, addr):
        """the Ref of the value that has that address, by the names of the data; None when it has none"""
        if self.in_block(addr):
            if not hasattr(self, 'spots'):
                self.spots = sorted((v[2], n) for n, v in self.names.items() if v[0] != 'obj')
            i = bisect.bisect_right(self.spots, (addr - self.org, '~')) - 1
            if i < 0:
                return None
            off, name = self.spots[i]
            if self.names[name][0] == 'ptr':
                return Ref(addr, 'uint', 0, (), '0x%x as uint' % addr)      # a pointer's marker, or past it
            return self.within(self.root(name), addr - self.org - off)
        for name, (et, count, _, _) in self.objs.items():
            a, step = self.at['nfs4_obj_' + name], self.p64[et]['total']
            if a <= addr < a + step * (count or 1):
                return self.within(self.root(name), addr - a)
        return None

    def within(self, ref, off):
        """the value off bytes into ref"""
        while True:
            size = self.item_size(ref)
            if ref.dims:
                size *= math.prod(ref.dims[1:])
                ref = Ref(ref.addr + off // size * size, ref.base, ref.ptrs, ref.dims[1:],
                          '%s[%d]' % (ref.text, off // size))
                off %= size
            elif off >= size:
                ref = Ref(ref.addr + off // size * size, ref.base, ref.ptrs, (), '%s[%d]' % (ref.text, off // size))
                off %= size
            elif ref.ptrs or ref.base in FMT:
                return ref
            else:
                last = None
                for o, t, n in self.fields[ref.base]:
                    if o <= off:
                        last = (o, t, n)
                if last is None or self.parse_type(last[1])[1]:
                    return Ref(ref.addr + (off & ~3), 'uint', 0, (), '%s + 0x%x' % (ref.text, off & ~3))
                inner = self.member(ref, *last)
                if off >= last[0] + self.item_size(inner) * math.prod(inner.dims):  # bytes without a field
                    return Ref(ref.addr + (off & ~3), 'uint', 0, (), '%s + 0x%x' % (ref.text, off & ~3))
                ref, off = inner, off - last[0]

    def differences(self, scope, a, b):
        """[(Ref, value in a, value in b)] of two states (Game.snapshot) of the same layout"""
        out, seen = [], set()
        for (start, size, step, count), x, y in zip(self.parts(scope), a, b):
            if x == y:
                continue
            for p in range(0, count * step or 1, step or 1):
                if x[p:p + size] != y[p:p + size]:
                    self.differ(start + p, x[p:p + size], y[p:p + size], out, seen)
        return out

    def differ(self, addr, x, y, out, seen):
        for i in range(0, len(x), 4):
            if x[i:i + 4] == y[i:i + 4]:
                continue
            for j in range(i, min(i + 4, len(x))):
                if x[j] == y[j]:
                    continue
                ref = self.name_at(addr + j) or Ref(addr + i, 'uint', 0, (), '0x%x as uint' % (addr + i))
                at = ref.addr - addr
                if at < 0 or at + self.item_size(ref) > len(x):         # over the edge of a piece
                    ref, at = Ref(addr + j, 'uchar', 0, (), '%s, its byte %d' % (ref.text, j - at)), j
                if ref.addr not in seen:
                    seen.add(ref.addr)
                    out.append((ref, *(self.value(lambda _, n, raw=raw: raw[at:at + n], Ref(ref.addr, ref.base))
                                       for raw in (x, y))))

    # ---- values ----
    def symbol(self, p):
        """what an address of the executable is: a function, a name of the data, or None"""
        if self.in_block(p):
            return 'data block +0x%x' % (p - self.org)
        i = bisect.bisect_right(self.addrs, p) - 1
        if i < 0 or p > self.addrs[-1] + 0x100000:
            return None
        a, n = self.syms[i]
        return n + ('+0x%x' % (p - a) if p != a else '')

    def span(self, ref):
        """(bytes to read from ref.addr for the whole of it: the pointers of an object are past its body)"""
        n = self.item_size(ref) * (math.prod(ref.dims) if ref.dims else 1)
        if ref.base in self.p64 and not ref.ptrs and not self.in_block(ref.addr):
            n = n - self.item_size(ref) + self.p64[ref.base]['total']
        return n

    def value(self, memory, ref, depth=2):
        """the value at ref as numbers, strings, lists and dicts"""
        if ref.dims:
            n = math.prod(ref.dims)
            if ref.base == 'char' and not ref.ptrs and len(ref.dims) == 1:
                return memory(ref.addr, n).split(b'\0')[0].decode('latin-1')
            if n > MAX_ITEMS:
                raise DataError('%s: %d elements; ask for some of them' % (ref.text, n))
            return [self.value(memory, self.index(memory, ref, i), depth) for i in range(ref.dims[0])]
        if ref.ptrs:
            p = struct.unpack('<Q', memory(ref.addr, 8))[0]
            if p == 0:
                return None
            s = '0x%x' % p
            if ref.base == 'char' and ref.ptrs == 1:
                try:
                    text = self.string(memory, p)
                except Exception:                       # not a string: the address says enough
                    return s
                return text if text is not None else s
            name = self.symbol(p)
            return s + (' ' + name if name else '')
        if ref.base in FMT:
            f = '<' + FMT[ref.base]
            v = struct.unpack(f, memory(ref.addr, struct.calcsize(f)))[0]
            if ref.base == 'float' and math.isfinite(v):
                v = float('%.9g' % v)
            return v if not isinstance(v, float) or math.isfinite(v) else str(v)
        if ref.base not in self.sizes:
            raise DataError('%s: no size for %s' % (ref.text, ref.type()))
        if depth <= 0:
            return '{%s}' % ref.base
        return {n: self.value(memory, self.member(ref, off, t, n), depth - 1)
                for off, t, n in self.fields[ref.base] if not n.startswith('_')}

    @staticmethod
    def string(memory, p):
        out = b''
        while len(out) < 512:
            step = 64 - p % 64                          # not over the end of a page
            part = memory(p, step)
            if b'\0' in part:
                out += part[:part.index(b'\0')]
                return out.decode('latin-1') if all(c >= 32 or c in (9, 10, 13) for c in out) else None
            out += part
            p += step
        return out.decode('latin-1')

    def read(self, memory, expr, depth=2):
        ref = self.resolve(memory, expr)
        n = self.span(ref)
        if 0 < n <= 0x40000 and (ref.dims or not ref.ptrs):
            memory = cached(memory, ref.addr, n)        # one round trip for the whole
        return ref, self.value(memory, ref, depth)

    def encode(self, memory, expr, value):
        """(ref, the bytes that give it the value): a number, a string for a char array, or a list"""
        ref = self.resolve(memory, expr)
        if ref.base == 'char' and not ref.ptrs and len(ref.dims) == 1 and isinstance(value, str):
            raw = value.encode('latin-1')
            if len(raw) >= ref.dims[0]:
                raise DataError('%s holds %d characters' % (ref.text, ref.dims[0] - 1))
            return ref, raw + b'\0' * (ref.dims[0] - len(raw))
        if not ref.ptrs and ref.base not in FMT:
            raise DataError('%s is a %s: write its fields' % (ref.text, ref.type()))
        f = '<' + ('Q' if ref.ptrs else FMT[ref.base])

        def flat(v, dims):
            if not dims:
                if isinstance(v, str):
                    try:
                        v = float(v) if f in ('<f', '<d') else int(v, 0)
                    except ValueError:
                        raise DataError('%s: not a number: %s' % (ref.text, v)) from None
                if isinstance(v, bool) or not isinstance(v, (int, float)) or (f not in ('<f', '<d') and v != int(v)):
                    raise DataError('%s: a %s, not %r' % (ref.text, ref.type(), v))
                v = v if f in ('<f', '<d') else int(v)
                if ref.base == 'char' and not ref.ptrs and 128 <= v < 256:
                    v -= 256
                try:
                    return struct.pack(f, v)
                except (struct.error, OverflowError):
                    raise DataError('%s: %r does not fit in %s' % (ref.text, v, ref.type())) from None
            if not isinstance(v, (list, tuple)) or len(v) != dims[0]:
                raise DataError('%s: a list of %d' % (ref.text, dims[0]))
            return b''.join(flat(x, dims[1:]) for x in v)
        return ref, flat(value, ref.dims)

    def condition(self, memory, text):
        """'g_cars[0].speed_xz > 60' as the command until of the channel wants it"""
        m = re.fullmatch(r'\s*(.+?)\s*(?:(==|!=|<=|>=|<|>)\s*([^\s=<>]+)|\s(changed))\s*', text)
        if not m:
            raise DataError('not a condition: %s (a name, == != < <= > >= and a number, or changed)' % text)
        ref = self.resolve(memory, m.group(1))
        if ref.dims or not ref.ptrs and ref.base not in FMT:
            raise DataError('%s is a %s: a condition takes one value' % (ref.text, ref.type()))
        f = 'Q' if ref.ptrs else FMT[ref.base]
        kind = {'f': 'f32', 'd': 'f64'}.get(f) or ('u' if f.isupper() else 'i') + str(8 * struct.calcsize('<' + f))
        if m.group(4):
            return '%x %s changed' % (ref.addr, kind)
        op = {'==': 'eq', '!=': 'ne', '<': 'lt', '<=': 'le', '>': 'gt', '>=': 'ge'}[m.group(2)]
        return '%x %s %s %s' % (ref.addr, kind, op, self.encode(memory, m.group(1), m.group(3))[1].hex())

    def find(self, text, limit=40):
        """the names, old names, notes and struct fields with the text (a regular expression, in any case)"""
        try:
            rx = re.compile(text, re.I)
        except re.error as e:
            raise DataError('not a regular expression: %s' % e) from None
        hits = []
        for n in self.names:
            r = self.rows.get(n, {})
            where = 0 if rx.search(n) else 1 if rx.search(r.get('aliases', '')) else 2 if rx.search(r.get('note', '')) \
                else None
            if where is not None:
                hits.append((where, n, self.names[n][1], (r.get('note') or r.get('aliases') or '')[:200]))
        hits.sort(key=lambda h: h[0])
        fields = [(s, n, t) for s in self.sizes for _, t, n in self.fields[s] if rx.search(n) or rx.search(s)]
        return [h[1:] for h in hits[:limit]], len(hits), fields[:limit], len(fields)


def cached(memory, start, size):
    """memory with one part read at once"""
    raw = memory(start, size)

    def get(addr, n):
        if start <= addr and addr + n <= start + size:
            return raw[addr - start:addr - start + n]
        return memory(addr, n)
    return get
