#!/usr/bin/env python3
"""ptr64_scan.py: the places with a pointer in objects of fixed layout (spec R09b T04).

Reads the sources of the game (the segment sources of src/game and src/lib, by tools/segnames.py; src/runtime/autodrive.c, src/headless/headless_game.c, src/headless/headless.c,
src/runtime/static_main.c) and lists every access that on x86-64 has to go through the macros of src/include/ptr64.h
(PSLOT, PSLOTN, PFIELD, PSIZE, PSLOT_SIDE), by form:
  slot         a cast to a pointer to pointer over an address: *(T **)(base + off), ((T **)&name)[i],
               *(fn_t *)(p + off) (a typedef of a function pointer), and the same through a local macro;
  macro        the definition of a local accessor macro (#define PC(p, off) (*(char **)((char *)(p) + (off))));
               with the offset as a parameter, each use is a slot site of its own;
  size      a literal equal to the i686 size of a struct with pointers (0xad4, 0x3bc...) in a copy, an
               allocation or an array step;
  block        an access past a name of the data block (char *)&name + off that lands on a pointer slot without a
               pointer cast (a pointer read as int);
  field        a ->/. access to a pointer field of a type embedded in other structs (TrackPos, MenuEntryHeader...),
               which on x86-64 is not a C member (PFIELD, D28);
  embedding  a cast to an embeddable type over base + off, or a call that passes base + off to a parameter of
               that type: a container that may have to be declared (ptr64.tsv, D28).

A place is (file, function, base, offset); symbols/ptr64/slots.tsv has one row per place, with the columns of the
R09a (type, note) and those of the R09b:
  class   typed (a struct of symbols/types), untyped (raw memory of an object without a struct), block (the
           data block), buffer (a buffer with the layout of a file, D17), false positive (memory whose pointers have
           the natural size: locals, C arrays of pointers, char **), review (to be classified by hand);
  struct   the struct of the place (or of the object, for ptr64.tsv), when known;
  state   pending, done (every access of the place goes through the macros), n/a (false positive) or review
           (a row the scan does not find in the source any more, or one of the R09a it could not match);
  accesses  how many accesses the place has in the source (raw + converted).
class, struct, type and note are kept from the file (edit them by hand); state and accesses are recomputed.

Usage:
  python -I tools/ptr64_scan.py scan [files...]     summary of the source (nothing is written)
  python -I tools/ptr64_scan.py update               rewrites symbols/ptr64/slots.tsv from the source
  python -I tools/ptr64_scan.py check [files...]    the counts per class and state; exit 1 if a place is
                                                    pending or review (only in the files given, if any)
  python -I tools/ptr64_scan.py list [files...]     the pending sites, one per line (file:line form base off)
Files are given as segNNN, a file name or a path."""
import collections
import glob
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from segnames import game_sources  # noqa: E402
SLOTS = os.path.join(ROOT, 'symbols', 'ptr64', 'slots.tsv')
TYPES_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_types.h')
DATA_STRUCT = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_struct.h')
DATA_FIELDS = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_fields.h')
DATA_C = os.path.join(ROOT, 'src', 'data', 'nfs4_data.c')
GLOBALS_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_globals.h')
FUNCS_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_funcs.h')
HEADERS = ['src/include/re.h', 'src/include/nfs4.h', 'src/include/autodrive.h', 'src/include/quickrace.h', 'src/include/platform/plat_sys.h',
           'src/include/platform/plat_net.h', 'src/include/platform/sdl_plat.h']
COLS = ['file', 'function', 'base', 'offset', 'type', 'class', 'struct', 'state', 'accesses', 'note']
WIN_PTR = {'HANDLE', 'HWND', 'HDC', 'HINSTANCE', 'HMODULE', 'HKEY', 'HMENU', 'HICON', 'HCURSOR', 'HBRUSH',
           'HFONT', 'HGDIOBJ', 'HBITMAP', 'HPALETTE', 'HGLOBAL', 'LPVOID', 'PVOID', 'LPSTR', 'LPCSTR', 'FARPROC',
           'WNDPROC', 'SOCKET', 'LPDIRECTDRAW', 'LPDIRECTDRAWSURFACE', 'HMMIO', 'HWAVEOUT', 'HMIDIOUT', 'HRGN',
           'LPARAM', 'WPARAM', 'LRESULT', 'DWORD_PTR', 'UINT_PTR', 'ULONG_PTR', 'INT_PTR', 'LONG_PTR', 'uintptr_t',
           'intptr_t'}
MACROS = ('PSLOT', 'PSLOTN', 'PFIELD', 'PSIZE', 'PSLOT_SIDE', 'PSLOT_RT')
DATA_BASE = 0x58f000


def sources():
    out = game_sources()          # A12: the segment sources in any folder of src/game and src/lib, at least 471
    out += [os.path.join(ROOT, 'src', *f.split('/'))
            for f in ('runtime/autodrive.c', 'runtime/quickrace.c', 'headless/headless_game.c', 'headless/headless.c', 'runtime/static_main.c')]
    return out


def rd(path):
    with open(path, encoding='utf-8', errors='replace', newline='') as f:
        return f.read()


# ---------------------------------------------------------------------------------------------------- the C text

def unwrap_data_macros(code):
    """PSLOT_DATA(x) -> (x) and NFS4_BLK(n) -> &n, padded to the same length (the lines stay), and the spans of the
    text they had, so that the scan reads the address the code computes and marks it converted."""
    spans = []
    out = list(code)
    for m in re.finditer(r'(?<!\w)(PSLOT_DATA|NFS4_BLK)\s*\(', code):
        if re.match(r'\s*#\s*define\s+(PSLOT_DATA|NFS4_BLK)\b', code[code.rfind('\n', 0, m.start()) + 1:]):
            continue
        e = match_paren(code, m.end() - 1)
        spans.append((m.start(), e))
        if m.group(1) == 'PSLOT_DATA':
            for k in range(m.start(), m.end() - 1):
                out[k] = ' '
        else:
            out[m.start():m.end()] = list(' ' * (m.end() - m.start() - 1) + '&')
            out[e - 1] = ' '
    return ''.join(out), spans


def blank(text):
    """The text with comments, strings and character literals turned into spaces (newlines kept), so that a
    position in it is the position in the file."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == '/' and i + 1 < n and text[i + 1] == '/':
            j = text.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif c == '/' and i + 1 < n and text[i + 1] == '*':
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def match_paren(s, i):
    """s[i] is an opening bracket: the index after its match (or len(s))."""
    pairs = {'(': ')', '[': ']', '{': '}'}
    stack = []
    j = i
    while j < len(s):
        c = s[j]
        if c in pairs:
            stack.append(pairs[c])
        elif c in ')]}':
            if stack and c == stack[-1]:
                stack.pop()
                if not stack:
                    return j + 1
            else:
                return j
        j += 1
    return len(s)


def split_top(s, seps):
    """s split at the characters of seps at depth 0: list of (sep, part); the first sep is ''."""
    parts, depth, cur, sep = [], 0, [], ''
    i = 0
    while i < len(s):
        c = s[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if depth == 0 and c in seps and i > 0 and s[i - 1] not in '-+*/(=<>!&|^,?:' and \
                not (c == '-' and i + 1 < len(s) and s[i + 1] == '>'):
            parts.append((sep, ''.join(cur)))
            cur, sep = [], c
        else:
            cur.append(c)
        i += 1
    parts.append((sep, ''.join(cur)))
    return parts


def norm(s):
    return re.sub(r'\s+', '', s)


CAST_RE = re.compile(r'^\((?:const)?(?:unsigned|signed)?(?:char|short|int|long|void|float|double|uintptr_t|'
                     r'intptr_t|size_t|[A-Z]\w*|struct\w+|\w+_t)\*\)')


def strip_parens(s):
    while s.startswith('(') and match_paren(s, 0) == len(s):
        s = s[1:-1]
    return s


def strip_casts(s):
    """norm()ed text without outer parentheses and leading casts to a plain pointer ((char *), (Car *)...)."""
    while True:
        s = strip_parens(s)
        m = CAST_RE.match(s)
        if m and len(s) > m.end():
            s = s[m.end():]
            continue
        return s


INT_RE = re.compile(r'^(0x[0-9a-fA-F]+|\d+)[uUlL]*$')


def lit(s):
    m = INT_RE.match(s)
    if m:
        return int(m.group(1), 0)
    # a constant expression of literals ((3)*4, 0x10+8): evaluated
    if re.match(r'^[0-9a-fA-Fx()*+\-<]+$', s or '') and re.search(r'\d', s) and \
            not re.search(r'[a-fA-F]', re.sub(r'0x[0-9a-fA-F]+', '', s)):
        try:
            v = eval(re.sub(r'\b0+(\d)', r'\1', s), {'__builtins__': {}})
            return v if isinstance(v, int) else None
        except Exception:
            return None
    return None


def decompose(expr):
    """An address expression (norm()ed) as (base, offset text, constant offset or None)."""
    e = strip_casts(expr)
    decompose.cast = e != norm(expr) and len(split_top(e, '+-')) == 1
    parts = split_top(e, '+-')
    base, const, rest = None, 0, []
    for sep, p in parts:
        t = strip_parens(p)
        v = lit(t)
        if v is not None:
            const += -v if sep == '-' else v
        elif base is None and sep != '-' and len(split_top(t, '*')) == 1:
            base = strip_casts(p)
            decompose.cast = strip_parens(p) != base and bool(CAST_RE.match(strip_parens(p)))
        else:
            rest.append(sep + p)
    if base is None:
        base = strip_casts(parts[0][1])
        rest = [s + p for s, p in parts[1:] if lit(strip_parens(p)) is None]
    base = re.sub(r'\((&[\w.\[\]>-]+)\)(?![\[.\-])', r'\1', base)     # *(T **)(&e[0]): the parentheses PSLOT_DATA left
    mb = re.match(r'^&(\(+)(\w+)(\)+)$', base)
    if mb and len(mb.group(1)) == len(mb.group(3)):
        base = '&' + mb.group(2)            # &((name)): a macro parameter
    off = hex(const)
    if rest:
        off = (off + ''.join(r if r[0] in '+-' else '+' + r for r in rest)) if const else \
            ''.join(rest).lstrip('+')
    return base, off, (const if not rest else None)


def root_ident(base):
    m = re.match(r'^&?[(*]*(\w+)', base)
    return m.group(1) if m else None


# ---------------------------------------------------------------------------------------------------- knowledge

class Types:
    def __init__(self):
        text = rd(TYPES_H)
        self.size, self.slots, self.pfields, self.embedded = {}, collections.defaultdict(set), {}, set()
        self.structs = set(re.findall(r'^typedef struct (\w+) \1;', text, re.M))
        # the i686 size and the i686 offsets of the pointer slots
        for t, v in re.findall(r'^#define P32S_(\w+) (0x[0-9a-f]+|\d+)', text, re.M):
            self.size[t] = int(v, 0)
        for t, o in re.findall(r'^#define P64_(\w+?)_(0x[0-9a-f]+) ', text, re.M):
            self.slots[t].add(int(o, 16))
        # the types embedded in others (their pointer fields are not C members on x86-64: PFIELD)
        self.embedded = set(re.findall(r'^struct (\w+) \{[^\n]*embedded in', text, re.M))
        for t, f in re.findall(r'^#define P64F_(\w+?)_(\w+)\(p\) ', text, re.M):
            if t in self.embedded:
                self.pfields.setdefault(f, set()).add(t)
        self.member_type = {}
        for t, mname in re.findall(r'^\s+struct (\w+) (\w+)(?:\[[^\]]*\])?;', text, re.M):
            if t in self.embedded:
                self.member_type[mname] = t
        # the pointer types that are only containers of an embedded one keep their own fields: only the embedded
        # types' fields need PFIELD
        self.ptr_types = set(self.size)


def ptr_typedefs():
    """The typedefs of nfs4_globals.h that are a pointer or an array of pointers: name -> number of words."""
    out = {}
    for t, n, dims in re.findall(r'^typedef ([^;()]*?\*)\s*(\w+)((?:\[(?:0x[0-9a-f]+|\d+)\])*);', rd(GLOBALS_H), re.M):
        k = 1
        for c in re.findall(r'\[(0x[0-9a-f]+|\d+)\]', dims):
            k *= int(c, 0)
        out[n] = k
    return out


def load_types():
    return Types()


class Block:
    """The data block: name -> address, and the addresses that hold a pointer on i686."""

    def __init__(self, types):
        st = rd(DATA_STRUCT)
        at = dict((f, int(a, 16)) for f, a in re.findall(r'^NFS4_AT\((\w+), (0x[0-9a-f]+)\)', rd(DATA_C), re.M))
        ph = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_ptr.h')
        pt = rd(ph) if os.path.exists(ph) else ''
        self.converted = 'NFS4FP(' in pt
        self.mirror = set(re.findall(r'^#define (\w+) NFS4FP\(', pt, re.M))
        self.objects = {}           # name -> the struct of an object of the block (g_cars: Car)
        for t, o in re.findall(r'^extern (\w+) nfs4_obj_(\w+)', pt, re.M):
            for n in re.findall(r'^#define (\w+) .*?nfs4_obj_%s\b' % o, pt, re.M):
                self.objects[n] = t
        g = rd(GLOBALS_H)
        tdefs = dict((n, (t, int(c, 0))) for t, n, c in
                     re.findall(r'^typedef (\w+) (\w+)\[(0x[0-9a-f]+|\d+)\];', g, re.M))
        tdefs.update((n, (t, 1)) for t, n in re.findall(r'^typedef (\w+) (\w+);', g, re.M))
        ptdefs = ptr_typedefs()
        fields = []
        body = st[st.index('struct nfs4_data_t {'):st.index('};', st.index('struct nfs4_data_t {'))]
        for line in body.split('\n')[1:]:
            m = re.match(r'^\s+(.+?)\s*(\w+)(\[[^\]]+\])?;', line)
            if not m:
                continue
            typ, name, arr = m.group(1).strip(), m.group(2), m.group(3)
            a = at.get(name)
            if a is None:
                m2 = re.match(r'^[a-z]_([0-9a-f]{6})$', name)
                if not m2:
                    continue
                a = int(m2.group(1), 16)
            fields.append((a, name, typ, arr))
        fields.sort()
        self.field_at = {}           # address -> field name (start)
        self.array_at = set()        # addresses where an array field starts (its name is an address)
        self.ptr = set()             # addresses with a pointer (i686)
        self.ptr_typed = set()       # the ones whose field has a pointer type (the appendix can take them)
        self.starts = [f[0] for f in fields]
        self.fields = fields
        for k, (a, name, typ, arr) in enumerate(fields):
            end = fields[k + 1][0] if k + 1 < len(fields) else DATA_BASE + 0x48f400
            self.field_at[a] = name
            if arr or typ in tdefs or ptdefs.get(typ, 1) > 1:
                self.array_at.add(a)
            if typ.endswith('*') or typ in ptdefs:
                for x in range(a, end - 3, 4):
                    self.ptr.add(x)
                    self.ptr_typed.add(x)
            else:
                t, cnt = (typ, 1)
                if typ in tdefs:
                    t, cnt = tdefs[typ]
                if t in types.slots and t in types.size:
                    for i in range(cnt):
                        for o in types.slots[t]:
                            self.ptr.add(a + i * types.size[t] + o)
                            self.ptr_typed.add(a + i * types.size[t] + o)
        self.names = {}
        for name, form, args in re.findall(r'^#define (\w+) (NFS4F[DCI])\(([^)]*)\)', rd(DATA_FIELDS), re.M):
            a = [x.strip() for x in args.split(',')]
            if form == 'NFS4FI':
                base = self.names.get(a[1])
                if base is not None:
                    self.names[name] = base + int(a[2], 0)
            elif a[1] in at:
                self.names[name] = at[a[1]]
            else:
                m2 = re.match(r'^[a-z]_([0-9a-f]{6})$', a[1])
                if m2:
                    self.names[name] = int(m2.group(1), 16)

    def addr(self, ident):
        if ident in self.names:
            return self.names[ident]
        m = re.match(r'^DAT_([0-9a-f]{8})$', ident or '')
        return int(m.group(1), 16) if m else None

    def is_array(self, ident):
        a = self.addr(ident)
        return a is not None and a in self.array_at

    def field_of(self, a):
        import bisect
        k = bisect.bisect_right(self.starts, a) - 1
        return self.fields[k] if k >= 0 else None


_HDR = []


def header_text():
    if not _HDR:
        t = ''
        for h in HEADERS + ['src/include/platform/sdl_video.h', 'src/include/nfs4_libc.h']:
            p = os.path.join(ROOT, h)
            if os.path.exists(p):
                t += blank(rd(p))
        _HDR.append(t)
    return _HDR[0]


def fn_typedefs(text):
    return set(re.findall(r'typedef[^;{}]*?\(\s*\*\s*(\w+)\s*\)\s*\(', text))


def embed_params(types):
    """Functions with a parameter of an embedded type: name -> list of the parameter indexes."""
    out = {}
    text = rd(FUNCS_H) if os.path.exists(FUNCS_H) else ''
    for h in HEADERS:
        p = os.path.join(ROOT, h)
        if os.path.exists(p):
            text += rd(p)
    for m in re.finditer(r'(\w+)\s*\(([^;{}()]*)\)\s*;', text):
        params = [x.strip() for x in m.group(2).split(',')]
        idx = [(i, re.match(r'^(?:struct\s+)?(\w+)', p).group(1)) for i, p in enumerate(params)
               if re.match(r'^(?:struct\s+)?(%s)\s*\*' % '|'.join(types.embedded), p)]
        if idx:
            out[m.group(1)] = idx
    return out


# ---------------------------------------------------------------------------------------------------- the scan

Site = collections.namedtuple('Site', 'file line func form base off const tipo conv cls struct')


class FileScan:
    def __init__(self, path, types, block, fntypes, eparams):
        self.path, self.types, self.block, self.eparams = path, types, block, eparams
        self.name = os.path.basename(path)
        self.text = rd(path)
        self.code, self.conv_spans = unwrap_data_macros(blank(self.text))
        self.lines = [0]
        for m in re.finditer('\n', self.code):
            self.lines.append(m.end())
        self.fntypes = fntypes | fn_typedefs(self.code) | WIN_PTR
        self.funcs = self.func_spans()
        self.sites = []

    def lineno(self, pos):
        import bisect
        return bisect.bisect_right(self.lines, pos)

    def func_spans(self):
        spans, depth, start = [], 0, 0
        c = self.code
        i = 0
        last_end = 0
        while i < len(c):
            ch = c[i]
            if ch == '#' and (i == 0 or c[i - 1] == '\n'):
                j = i
                while True:
                    j = c.find('\n', j)
                    if j < 0 or c[j - 1] != '\\':
                        break
                    j += 1
                i = len(c) if j < 0 else j
                continue
            if ch == '{':
                if depth == 0:
                    head = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', '', c[last_end:i], flags=re.M)
                    m = re.search(r'(\w+)\s*\([^;{}]*\)\s*$', head)
                    name = m.group(1) if m and not re.search(r'=\s*$', head) else None
                    start = last_end
                    for pm in re.finditer(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', c[last_end:i], re.M):
                        start = last_end + pm.end()
                    fname = name
                depth += 1
            elif ch == '}':
                depth -= 1
                if depth == 0:
                    if fname:
                        spans.append((start, i + 1, fname))
                    last_end = i + 1
            elif ch == ';' and depth == 0:
                last_end = i + 1
            i += 1
        return spans

    def func_at(self, pos):
        for a, b, n in self.funcs:
            if a <= pos < b:
                return n, a, b
        return '', 0, len(self.code)

    def decl_type(self, ident, pos):
        """The declared type of ident around pos: ('T', stars) for a struct T *, ('raw', stars) for char/int/void
        pointers, None if not found."""
        _, a, b = self.func_at(pos)
        scopes = [self.code[a:b], self.code, header_text()]
        for sc in scopes:
            m = re.search(r'(?<![\w>.])((?:const\s+)?(?:struct\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*)\s*(\*+)\s*'
                          r'(?:const\s+)?%s\s*[;,)=\[]' % re.escape(ident), sc)
            if m:
                t = re.sub(r'^(const\s+)?(struct\s+)?', '', m.group(1)).strip()
                return t, len(m.group(2))
            m = re.search(r'(?<![\w>.])((?:unsigned\s+|signed\s+)?(?:char|short|int|long|float|double|uintptr_t|'
                          r'[A-Z]\w*|\w+_t))\s+%s\s*(\[|;|,|=|\))' % re.escape(ident), sc)
            if m:
                return m.group(1), 0
        return None

    ESIZE = {'char': 1, 'unsignedchar': 1, 'signedchar': 1, 'short': 2, 'unsignedshort': 2, 'int': 4,
             'unsignedint': 4, 'unsigned': 4, 'long': 4, 'unsignedlong': 4, 'float': 4, 'double': 8}

    def address(self, o, pos):
        """decompose() plus the C pointer arithmetic: x + k with x an int * is 4k bytes."""
        base, off, const = decompose(o)
        mp = re.match(r'^\((?:const)?(?:unsigned|signed)?\w+\*\*+\)(\w+)$', base)
        if mp:
            # (T **)x + k: k pointers of the i686, 4k bytes ((Car **)grp + (0x19), PSLOT_DATA of an element)
            base = mp.group(1)
            if const is not None:
                const *= 4
                off = hex(const)
            else:
                off = '(%s)*4' % strip_parens(off.lstrip('+'))
            return base, off, const
        if not decompose.cast and re.match(r'^\w+$', base) and const and self.block.addr(base) is None:
            dt = self.decl_type(base, pos)
            if dt and dt[1] == 1:
                es = self.ESIZE.get(norm(dt[0]))
                if es and es > 1:
                    const *= es
                    off = hex(const)
        return self.elem(base, off, const, pos)

    def elem(self, base, off, const, pos):
        """&X[k] (+ off): X and the offset k * the element size, when X is a pointer of a plain type."""
        m = re.match(r'^&(\w+)\[(.+)\]$', base)
        if not m or self.block.addr(m.group(1)) is not None:
            return base, off, const
        dt = self.decl_type(m.group(1), pos)
        if not dt:
            return base, off, const
        t, stars = dt
        es = self.ESIZE.get(norm(t)) if stars <= 1 else None
        if es is None:
            return base, off, const
        k = lit(m.group(2))
        if k is not None and const is not None:
            return m.group(1), hex(const + k * es), const + k * es
        return m.group(1), '%s*%d+%s' % (m.group(2), es, off), None

    def in_conv(self, pos):
        return any(a <= pos < b for a, b in self.conv_spans)

    def add(self, pos, form, base, off, const, tipo, conv, cls=None, struct=None, opos=None):
        if opos is not None and self.in_conv(opos):
            conv = True
        func = self.func_at(pos)[0]
        self.sites.append(Site(self.name, self.lineno(pos), func, form, base, off, const, tipo, conv, cls, struct))

    # ---- classification of a base
    def classify(self, base, const, pos, cast_ptr=True, indexed=False):
        """(class, struct) of a place with this base."""
        if base.startswith('&'):
            rid = root_ident(base)
            if rid in self.block.objects:
                return 'typed', self.block.objects[rid]
            if self.block.addr(rid) is not None:
                return 'block', ''
            if rid and re.match(r'^&[(]*\w+\(', base):
                return 'untyped', ''           # the address of a slot reached by a macro or a call
            dt = self.decl_type(rid, pos) if rid else None
            if dt is None:
                return 'review', ''
            if re.match(r'^&[(]*\w+[)]*$', base) is None and dt[0] in self.types.structs and dt[1] >= 1:
                return 'review', dt[0]
            if re.match(r'^&[(]*\w+[)]*$', base) is None and dt[1] >= 1:
                return 'untyped', ''           # &p[k], &p->f of a raw pointer
            return 'false positive', ''
        rid = root_ident(base)
        if rid is None:
            return 'review', ''
        if self.block.is_array(rid) and re.match(r'^\w+$', base):
            return 'block', ''
        m = re.match(r'^\(\*?(?:struct)?([A-Z]\w*)\*\)', base)
        if not m and re.match(r'^\w+$', base) is None:
            return 'untyped', ''       # a member, a call, an element, a pointer read: the object behind it
        if not m and self.block.addr(rid) is not None:
            return 'untyped', ''       # the value of a name of the block: the object it points to
        dt = (m.group(1), 1) if m else self.decl_type(rid, pos)
        ls = self.code.rfind('\n', 0, pos) + 1
        if dt is None and re.match(r'[ \t]*#[ \t]*define', self.code[ls:]):
            return 'untyped', ''           # a parameter of a macro
        if dt is None:
            return 'review', ''
        t, stars = dt
        if t in self.types.structs and stars == 1:
            if const is not None and t in self.types.slots and const not in self.types.slots[t]:
                return 'review', t
            return 'typed', t
        if stars >= 2 and not cast_ptr:
            return 'false positive', ''
        if stars >= 2 and (const in (0, None)) and t in ('char', 'void', 'unsignedchar') or \
                (stars >= 2 and t in self.types.structs):
            return 'false positive', ''
        if stars == 0 and t not in ('uintptr_t',):
            return 'review', ''
        return 'untyped', ''

    # ---- the forms
    def scan(self):
        c = self.code
        macro_defs = self.scan_macros()
        self.scan_casts(c, macro_defs)
        self.scan_macro_uses(c, macro_defs)
        self.scan_converted(c)
        self.scan_sizes(c)
        self.scan_fields(c)
        self.scan_embeds(c)
        self.scan_block_beyond(c)
        self.scan_mirror_beyond(c)
        return self.sites

    def ptr_casts(self, s):
        """(start, end, pointee) of every cast to a pointer to pointer in s."""
        out = []
        for m in re.finditer(r'\(\s*((?:const\s+)?(?:struct\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*\s*\*?)\s*'
                             r'\*\s*(\*+)?\s*\)', s):
            t = m.group(1).strip()
            if t.split()[-1].rstrip('*') in self.fntypes:
                out.append((m.start(), m.end(), t))
                continue
            if not t.endswith('*') and not m.group(2):
                continue
            out.append((m.start(), m.end(), norm(t).rstrip('*') + '*' * (1 if t.endswith('*') else 0) +
                        '*' * len(m.group(2) or '')))
        for m in re.finditer(r'\(\s*[A-Za-z_][\w\s]*\*?\s*\(\s*\*\s*\*\s*\)\s*\([^()]*\)\s*\)', s):
            out.append((m.start(), m.end(), 'fn*'))
        return out

    def operand(self, s, j):
        """The operand that starts at s[j] (after a cast): (text, end)."""
        while j < len(s) and s[j] in ' \t\n':
            j += 1
        if j >= len(s):
            return '', j
        if s[j] == '(':
            # a cast followed by an operand, or a parenthesized expression
            e = match_paren(s, j)
            inner = s[j:e]
            if CAST_RE.match(norm(inner)) and not re.match(r'^\(\s*\w+\s*\)$', inner):
                t, e2 = self.operand(s, e)
                return inner + t, e2
            k = e
        else:
            k = j
            if s[k] in '&*':
                k += 1
                while k < len(s) and s[k] in ' \t':
                    k += 1
                if k < len(s) and s[k] == '(':
                    k = match_paren(s, k)
            m = re.match(r'\w+', s[k:])
            if m:
                k += m.end()
        while k < len(s):
            m = re.match(r'\s*(\[|\(|->\s*\w+|\.\s*\w+)', s[k:])
            if not m:
                break
            if m.group(1) in '[(':
                k = match_paren(s, k + m.start(1))
            else:
                k += m.end()
        return s[j:k], k

    def cast_site(self, s, cs, ce, pointee, offset_pos, macro=None):
        """A cast at s[cs:ce]: the site (base, off, const) or None if it is not over an address."""
        if re.search(r'sizeof\s*\(?\s*$', s[max(0, cs - 12):cs]):
            return None
        opnd, oe = self.operand(s, ce)
        if not opnd.strip():
            return None
        o = norm(opnd)
        idx_const, idx = 0, None
        mi = re.match(r'^\s*\[', s[oe:oe + 4]) if s[cs - 1:cs] == '(' else None
        # ((T **)X)[i]: the closing parenthesis of the group comes right after the operand
        rest = s[oe:]
        mg = re.match(r'\s*\)\s*\[', rest)
        if mg and cs > 0 and s[cs - 1] == '(':
            ie = match_paren(s, oe + mg.end() - 1)
            idx = norm(s[oe + mg.end():ie - 1])
        if o.startswith('PSLOT') or o.startswith('PFIELD'):
            return None
        base, off, const = self.address(o, cs)
        if idx is not None:
            v = lit(idx)
            width = 4
            if const is not None and v is not None:
                const, off = const + v * width, hex(const + v * width)
            else:
                off = (off + '+' if off != '0x0' else '') + '(%s)*4' % idx
                const = None
        return base, off, const

    def scan_macros(self):
        """The local accessor macros: name -> (params, base param index or None, off param index or None, body)."""
        defs = {}
        for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(\(([^)]*)\))?[ \t]*((?:[^\n]*\\\n)*[^\n]*)', self.code,
                             re.M):
            name, params, body = m.group(1), m.group(3), m.group(4)
            if name in MACROS:
                continue
            pl = [p.strip() for p in params.split(',')] if params is not None else []
            # a macro whose body went through PSLOT_DATA / NFS4_BLK: its accesses are converted
            dconv = any(m.start(4) <= a < m.end(4) for a, b in self.conv_spans)
            mg = re.search(r'\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(', body)
            if mg and mg.group(1) in pl:
                r = self.cast_site(body, mg.start() + 1, mg.end() - 1, '?', 0)
                if r:
                    defs[name] = ('generic', pl, pl.index(mg.group(1)), r[0], r[1], dconv)
                continue
            casts = self.ptr_casts(body)
            conv = bool(re.search(r'\b(PSLOT|PSLOTN|PFIELD|PSLOT_SIDE|PSLOT_RT)\s*\(', body))
            if not casts and not conv:
                continue
            bstart = m.start(4)
            info = None
            for cs, ce, pointee in casts:
                r = self.cast_site(body, cs, ce, pointee, bstart)
                if r is None:
                    continue
                base, off, const = r
                bi = pl.index(root_ident(base)) if root_ident(base) in pl else None
                oi = None
                for k, p in enumerate(pl):
                    if p and re.search(r'\b%s\b' % re.escape(p), off):
                        oi = k
                if oi is not None:
                    info = (pl, bi, oi, pointee, base, off, dconv)
                    defs[name] = info
                    break
                # fixed offset: the definition is the place
                if bi is not None:
                    b = '%s(%s)' % (name, ','.join(pl))
                    cls, st = 'untyped', ''
                else:
                    b = base
                    cls, st = self.classify(base, const, m.start(), True)
                self.add(m.start(), 'macro', b, off, const, pointee, dconv, cls, st)
                defs.setdefault(name, None)
            if conv:
                # a macro over PSLOT / PFIELD: which parameters are the type, the object and the offset
                mm = re.search(r'\b(PSLOT|PSLOTN|PSLOT_SIDE|PFIELD)\s*\(\s*(\w+)\s*,\s*([^,]+?)\s*,\s*([^,)]+)', body)
                if mm and mm.group(4).strip() not in pl and mm.group(1) != 'PFIELD':
                    # a fixed offset: the definition is the place (G_CLICK(g) over PSLOT(MenuEntry, g, 0x80))
                    v = lit(mm.group(4).strip())
                    st = mm.group(2) if mm.group(2) in self.types.slots else ''
                    self.add(m.start(), 'macro', '%s(%s)' % (name, ','.join(pl)), hex(v) if v is not None else
                             norm(mm.group(4)), v, '', True, 'typed' if st else 'untyped', st)
                    defs.setdefault(name, None)
                elif mm:
                    defs[name] = (pl, mm.group(2), norm(mm.group(3)), 'conv', mm.group(4).strip(), mm.group(1), True)
                elif name not in defs:
                    defs[name] = None
        return defs

    def scan_casts(self, c, macro_defs):
        # outside macro definitions
        pp = [(m.start(), m.end()) for m in re.finditer(r'^[ \t]*#[ \t]*define(?:[^\n]*\\\n)*[^\n]*', c, re.M)]

        def in_pp(pos):
            return any(a <= pos < b for a, b in pp)
        for cs, ce, pointee in self.ptr_casts(c):
            if in_pp(cs):
                continue
            r = self.cast_site(c, cs, ce, pointee, 0)
            if r is None:
                continue
            base, off, const = r
            cls, st = self.classify(base, const, cs, True)
            self.add(cs, 'slot', base, off, const, pointee, False, cls, st, opos=ce)

    def scan_macro_uses(self, c, macro_defs):
        for name, info in macro_defs.items():
            if info is None:
                continue
            if info[0] == 'generic':
                self.generic_uses(c, name, info)
                continue
            pl, bi, oi, pointee, dbase, doff, dconv = info
            for m in re.finditer(r'(?<![\w#])%s\s*\(' % re.escape(name), c):
                line_start = c.rfind('\n', 0, m.start()) + 1
                if re.match(r'[ \t]*#[ \t]*define', c[line_start:m.start()]):
                    continue
                e = match_paren(c, m.end() - 1)
                args = [norm(a) for _, a in split_top(c[m.end():e - 1], ',')]
                if pointee == 'conv':
                    # pl, type, object, 'conv', offset, macro: each one a parameter of the macro or a text
                    def arg(x):
                        x = x.strip()
                        return args[pl.index(x)] if x in pl and pl.index(x) < len(args) else x
                    st, base, off = arg(bi), arg(oi), arg(dbase)
                    b2, o2, c2 = self.address(norm(base) + '+' + off, m.start()) if doff != 'PFIELD' else \
                        (strip_casts(norm(base)), off, None)
                    self.add(m.start(), 'field' if doff == 'PFIELD' else 'slot', b2, o2, c2, '', True,
                             'typed' if st in self.types.slots else 'untyped', st if st in self.types.slots else '')
                    continue
                if oi is None or oi >= len(args):
                    continue
                def subst(t):
                    for p, a in zip(pl, args):
                        if p:
                            t = re.sub(r'\b%s\b' % re.escape(p), '(%s)' % a, t)
                    return t
                b2, off, const = decompose(subst(dbase) + '+' + subst(doff))
                cls, st = self.classify(b2, const, m.start(), True)
                self.add(m.start(), 'slot', b2, off, const, pointee, dconv, cls, st)

    def generic_uses(self, c, name, info):
        _, pl, ti, dbase, doff, dconv = info
        for m in re.finditer(r'(?<![\w#])%s\s*\(' % re.escape(name), c):
            line_start = c.rfind('\n', 0, m.start()) + 1
            if re.match(r'[ \t]*#[ \t]*define[ \t]+%s\b' % re.escape(name), c[line_start:]):
                continue
            e = match_paren(c, m.end() - 1)
            args = [norm(a) for _, a in split_top(c[m.end():e - 1], ',')]
            if c[line_start:m.start()].lstrip().startswith('#') and not \
                    re.match(r'[ \t]*#[ \t]*define[ \t]+\w+\(', c[line_start:m.start()]):
                continue
            if ti >= len(args):
                continue
            t = args[ti]
            if not (t.endswith('*') or t in self.fntypes or re.search(r'\(\*+\)', t)):
                continue

            def subst(x):
                for p, a in zip(pl, args):
                    if p:
                        x = re.sub(r'\b%s\b' % re.escape(p), '(%s)' % a, x)
                return x
            b2, off, const = decompose(subst(dbase) + '+' + subst(doff))
            cls, st = self.classify(b2, const, m.start(), True)
            self.add(m.start(), 'slot', b2, off, const, t, dconv, cls, st)

    def scan_converted(self, c):
        for m in re.finditer(r'(?<!\w)(PSLOT|PSLOTN|PSLOT_SIDE|PFIELD|PSIZE)\s*\(', c):
            line_start = c.rfind('\n', 0, m.start()) + 1
            if re.match(r'[ \t]*#[ \t]*define', c[line_start:m.start()]):
                continue
            e = match_paren(c, m.end() - 1)
            args = [norm(a) for _, a in split_top(c[m.end():e - 1], ',')]
            k = m.group(1)
            if k in ('PSLOT', 'PSLOTN') and len(args) >= 3:
                base = strip_casts(args[1])
                off = args[2] if k == 'PSLOT' else '%s+[%s]' % (args[2], args[3] if len(args) > 3 else '?')
                self.add(m.start(), 'slot', base, off, lit(args[2]) if k == 'PSLOT' else None, '', True, 'typed',
                         args[0])
            elif k == 'PSLOT_SIDE' and len(args) >= 3:
                self.add(m.start(), 'slot', strip_casts(args[1]), args[2], lit(args[2]), '', True, 'buffer', '')
            elif k == 'PFIELD' and len(args) >= 3:
                self.add(m.start(), 'field', strip_casts(args[1]), args[2], None, '', True, 'typed', args[0])
            elif k == 'PSIZE' and args:
                self.add(m.start(), 'size', 'PSIZE', hex(self.types.size.get(args[0], 0)), None, '', True,
                         'typed', args[0])

    def scan_sizes(self, c):
        sizes = {}
        for t, v in self.types.size.items():
            if v >= 0x20 and t not in self.types.embedded:
                sizes.setdefault(v, []).append(t)
        for t in self.types.embedded:
            sizes.setdefault(self.types.size[t], []).append(t)
        calls = r'(?:memcpy|memmove|memset|bcopy|bzero|memclear|malloc|calloc|realloc|qsort|\w*_alloc\w*|' \
                r'\w*alloc_\w*|\w*_copy\w*|\w*memcpy\w*)'
        for m in re.finditer(r'(?<![\w.])(0x[0-9a-fA-F]+)\b', c):
            v = int(m.group(1), 16)
            if v not in sizes:
                continue
            ctx_l = c[max(0, m.start() - 3):m.start()]
            ctx_r = c[m.end():m.end() + 3]
            mul = '*' in ctx_l or ctx_r.lstrip().startswith('*')
            # the argument of a call, and which one
            k = m.start()
            depth = 0
            call = None
            argi = 0
            while k > 0 and k > m.start() - 400:
                k -= 1
                if c[k] == ')':
                    depth += 1
                elif c[k] == '(':
                    if depth == 0:
                        mm = re.search(r'(\w+)\s*$', c[max(0, k - 60):k])
                        call = mm.group(1) if mm else None
                        break
                    depth -= 1
                elif c[k] == ',' and depth == 0:
                    argi += 1
                elif c[k] in ';{}':
                    break
            if not mul and not (call and re.match('^' + calls + '$', call)):
                continue
            # the size argument of the copies and the allocations (not an offset passed to memcpy)
            size_arg = {'memcpy': 2, 'memmove': 2, 'memset': 2, 'bcopy': 2, 'memclear': 1, 'bzero': 1, 'malloc': 0,
                        'realloc': 1}
            if not mul and call in size_arg and argi != size_arg[call]:
                continue
            if not mul and call and re.match(r'^\w*_alloc\w*$', call) and argi != 1:
                continue
            # the small sizes only in an allocation (0x20, 0xc... are everywhere)
            if v < 0x40 and not (call and not mul and 'alloc' in call):
                continue
            line_start = c.rfind('\n', 0, m.start()) + 1
            if re.match(r'[ \t]*#[ \t]*(define|if)', c[line_start:m.start()]) and not mul:
                continue
            ts = sorted(set('MenuEntry' if t.startswith('MenuEntry') else t for t in sizes[v]))
            # the size of the original kept on purpose, with the pointers done by the macro on the same line
            le = c.find('\n', m.end())
            done = bool(re.search(r'\b(PCLEARED|DATA_CLEARED|DATA_MOVED)\s*\(', c[line_start:le if le >= 0 else None]))
            self.add(m.start(), 'size', call + '()' if call and not mul else '*', m.group(1).lower(), v,
                     '', done, 'typed' if len(ts) == 1 else 'review', '/'.join(ts))

    def scan_fields(self, c):
        names = self.types.pfields
        if not names:
            return
        for m in re.finditer(r'(->|\.)\s*(%s)\b(?!\s*\()' % '|'.join(sorted(names)), c):
            # the receiver
            k = m.start()
            j = k
            while j > 0 and (c[j - 1].isalnum() or c[j - 1] in '_]).>-' or c[j - 1] == ' '):
                if c[j - 1] in '])':
                    depth = 0
                    while j > 0:
                        j -= 1
                        if c[j] in '])':
                            depth += 1
                        elif c[j] in '[(':
                            depth -= 1
                            if depth == 0:
                                break
                    continue
                if c[j - 1] == ' ' and not (c[j - 2:j - 1].isalnum() or c[j - 2:j - 1] in '_])'):
                    break
                if c[j - 1] == ' ':
                    break
                j -= 1
            recv = norm(c[j:k])
            mc = CAST_RE.match(recv)
            if mc and recv[mc.end():]:
                recv = recv[mc.end():]      # (char *)p->f: the cast is of the whole access
            line_start = c.rfind('\n', 0, m.start()) + 1
            if re.match(r'[ \t]*#', c[line_start:m.start()]) and \
                    not re.match(r'[ \t]*#[ \t]*define', c[line_start:m.start()]):
                continue
            ts = names[m.group(2)]
            rt = self.recv_type(recv, m.start())
            if rt is False or (rt and rt not in ts):
                continue            # a field of the same name in another type
            self.add(m.start(), 'field', recv, m.group(2), None, '', False, 'typed' if rt else 'review',
                     rt or '/'.join(sorted(ts)))

    def recv_type(self, recv, pos):
        """The type of the receiver of a field access: an embedded type, None (unknown) or False (another type)."""
        r = strip_parens(re.sub(r'\[[^\]]*\]$', '', strip_parens(recv)))
        mm = re.search(r'(?:->|\.)(\w+)$', r)
        if mm:
            return self.types.member_type.get(mm.group(1), False)
        mc = re.match(r'^\(\(?(?:struct)?(\w+)\*\)', r)
        if mc:
            return mc.group(1) if mc.group(1) in self.types.embedded else False
        if re.match(r'^\w+$', r):
            dt = self.decl_type(r, pos)
            if dt is None:
                return None
            return dt[0] if dt[0] in self.types.embedded else False
        return None

    def scan_embeds(self, c):
        if not self.types.embedded:
            return
        emb = '|'.join(sorted(self.types.embedded))
        for m in re.finditer(r'\(\s*(?:struct\s+)?(%s)\s*\*\s*\)' % emb, c):
            opnd, _ = self.operand(c, m.end())
            base, off, const = self.address(norm(opnd), m.start())
            if off == '0x0':
                continue
            cls, st = self.classify(base, const, m.start(), False)
            self.add(m.start(), 'embedding', base, off, const, m.group(1) + '*', False,
                     cls if cls != 'false positive' else 'review', m.group(1))
        for fname, idx in self.eparams.items():
            for m in re.finditer(r'(?<![\w.>])%s\s*\(' % re.escape(fname), c):
                e = match_paren(c, m.end() - 1)
                args = [a for _, a in split_top(c[m.end():e - 1], ',')]
                for i, et in idx:
                    if i >= len(args):
                        continue
                    a = norm(args[i])
                    if '+' not in strip_parens(a) or re.match(r'^\(\w+\*\)\(?[\w&]', a) and '->' in a:
                        continue
                    base, off, const = self.address(a, m.start())
                    if off == '0x0':
                        continue
                    cls, st = self.classify(base, const, m.start(), False)
                    self.add(m.start(), 'embedding', base, off, const, fname + '()', False,
                             cls if cls != 'false positive' else 'review', et)

    def scan_mirror_beyond(self, c):
        """(T *)&name + k or ((T *)&name)[k] with T not a pointer, name a pointer word read through the mirror: the
        bytes around it are in the block (NFS4_BLK)."""
        if not self.block.mirror:
            return
        for m in re.finditer(r'\(\s*(?:const\s+)?((?:unsigned\s+|signed\s+)?(?:char|short|int|long|float|double|'
                             r'uintptr_t|intptr_t|void))\s*\*\s*\)\s*(\(?)\s*&\s*\(?\s*(\w+)\s*\)?', c):
            name = m.group(3)
            if name not in self.block.mirror:
                continue
            k = m.end()
            if m.group(2):
                k = match_paren(c, m.start(2))
            rest = c[k:k + 40]
            mm = re.match(r'\s*\)?\s*([+\-\[])', rest)
            if not mm:
                continue
            if mm.group(1) == '[' and not rest.lstrip().startswith(')'):
                continue            # (T *)(&name)[k], &name[k]: an element, of the type of the name
            e = k + mm.end()
            if mm.group(1) == '[':
                ie = match_paren(c, e - 1)
                off = '[%s]' % norm(c[e:ie - 1])
            else:
                mo = re.match(r'\s*(\(?[^;,)]*)', c[e:])
                off = mm.group(1) + norm(mo.group(1)) if mo else mm.group(1)
            v = lit(off.lstrip('+'))
            self.add(m.start(), 'block', '&' + name, off, v, norm(m.group(1)) + '*', False, 'block', '',
                     opos=m.start(3))

    def scan_block_beyond(self, c):
        """(char *)&name + const read through a non-pointer cast landing on a pointer slot of the block."""
        for m in re.finditer(r'\*\s*\(\s*((?:unsigned\s+)?(?:int|long|short|char|float|uintptr_t|'
                             r'unsigned))\s*\*\s*\)\s*\(', c):
            e = match_paren(c, m.end() - 1)
            o = norm(c[m.end() - 1:e])
            base, off, const = decompose(o)
            if not base.startswith('&') or const is None:
                continue
            a = self.block.addr(root_ident(base))
            if a is None or not re.match(r'^&\w+$', base):
                continue
            if a + const in self.block.ptr:
                self.add(m.start(), 'block', base, off, const, norm(m.group(1)), False, 'block', '')


# ---------------------------------------------------------------------------------------------------- places

def place_key(s):
    return (s.file, s.func, s.base, s.off)


def site_state(s, block):
    """pending / done for one site."""
    if s.conv:
        return 'done'
    if s.cls == 'block' and s.form != 'size':
        if not block.converted:
            return 'pending'
        name = root_ident(s.base)
        if name in block.mirror and re.match(r'^&[(]*\w+[)]*$', s.base) and s.form in ('slot', 'macro'):
            # the name reads the mirror: its own word, or a run of pointer words 4 bytes apart
            if s.const == 0:
                return 'done'
            if s.const is None and re.match(r'^(0x[0-9a-f]+\+)?\(.*\)\*4$', s.off):
                return 'done'      # ((T **)&name)[k]: the word k, in the mirror for any k
        return 'pending'
    return 'pending'


def scan_all(files=None):
    types = load_types()
    block = Block(types)
    fnt = set()
    for h in HEADERS + ['src/include/data/nfs4_types.h', 'src/include/data/nfs4_funcs.h']:
        p = os.path.join(ROOT, h)
        if os.path.exists(p):
            fnt |= fn_typedefs(blank(rd(p)))
    ep = embed_params(types)
    sites = []
    for path in sources():
        if files and os.path.basename(path) not in files:
            continue
        sites += FileScan(path, types, block, fnt, ep).scan()
    return sites, block, types


def read_slots():
    if not os.path.exists(SLOTS):
        return []
    with open(SLOTS, encoding='utf-8', newline='') as f:
        lines = f.read().split('\n')
    hdr = lines[0].split('\t')
    rows = []
    for ln in lines[1:]:
        if not ln.strip():
            continue
        v = ln.split('\t')
        rows.append(dict(zip(hdr, v + [''] * (len(hdr) - len(v)))))
    return rows


def write_slots(rows):
    head = ['# slots.tsv: the places with a pointer in objects of fixed layout (R09a T03 onward; columns of the R09b '
            'by tools/ptr64_scan.py update: class, struct, state, accesses). Edit class, struct, type and note by '
            'hand; state and accesses come from the source.']
    with open(SLOTS, 'w', encoding='utf-8', newline='') as f:
        f.write('\t'.join(COLS) + '\n')
        for r in rows:
            f.write('\t'.join(str(r.get(c, '')).replace('\t', ' ') for c in COLS) + '\n')
    return head


def build_places(sites, block):
    places = collections.OrderedDict()
    for s in sites:
        k = place_key(s)
        p = places.get(k)
        if p is None:
            p = places[k] = {'file': s.file, 'function': s.func, 'base': s.base, 'offset': s.off,
                             'type': s.tipo, 'class': s.cls, 'struct': s.struct, 'form': s.form,
                             'sites': []}
        p['sites'].append(s)
        if s.conv and s.struct and not p['struct']:
            p['struct'] = s.struct
    for p in places.values():
        st = [site_state(s, block) for s in p['sites']]
        p['state_auto'] = 'done' if all(x == 'done' for x in st) else 'pending'
        p['accesses'] = len(p['sites'])
    return places


def old_match(old, places_by_file):
    """The places of the scan that an R09a row names: its functions (with wildcards, parentheses dropped) and its
    offsets (every number of the column; 0 when none); the base is free text and is only a tie-breaker."""
    import fnmatch
    fl = re.sub(r'\([^)]*\)', '', old.get('function', ''))
    funcs = [f.strip() for f in re.split(r'[,/;]| e ', fl) if f.strip()]
    d = re.sub(r'\([^)]*\)', '', old.get('offset', ''))
    offs = set(int(x, 0) for x in re.findall(r'\b(0x[0-9a-fA-F]+|\d+)\b', d))
    offs = offs or {0}
    words = set(re.findall(r'\w+', old.get('base', '')))
    cand = []
    for p in places_by_file.get(old.get('file', ''), []):
        if funcs and p['function'] and not any(fnmatch.fnmatchcase(p['function'], f) for f in funcs):
            continue
        nums = set(int(x, 0) for x in re.findall(r'\b(0x[0-9a-fA-F]+|\d+)\b', p['offset']))
        if p['sites'][0].const is not None:
            nums.add(p['sites'][0].const)
        if nums & offs or (not nums and 0 in offs):
            cand.append(p)
    named = [p for p in cand if (root_ident(p['base']) or '') in words]
    return named or cand


def r09a_class(r, block, types):
    """An R09a row with no raw access in the scan: (class, struct, state, why)."""
    words = re.findall(r'\w+', r.get('base', ''))
    first = words[0] if words else ''
    if block.addr(first) is not None:
        a = block.addr(first)
        ok = block.converted and (first in block.mirror or first in block.objects or a in block.ptr_typed)
        return 'block', '', 'done' if ok else 'pending', 'R09a with no raw access: name of the block'
    if first in types.structs:
        if first in types.embedded:
            return 'typed', first, 'done', 'R09a with no raw access: field of an embedded type (places of the field form)'
        return 'typed', first, 'done', 'R09a with no raw access: field of the struct (the block of the type covers it)'
    return 'review', '', 'review', 'R09a with no raw access found by the scan'


def merge(places, rows, block, types):
    """The rows of slots.tsv: the places of the scan, with the hand columns of the file kept."""
    by_key = {}
    old_r09a = []
    for r in rows:
        if r.get('class'):
            by_key[(r['file'], r['function'], r['base'], r['offset'])] = r
        else:
            old_r09a.append(r)
    by_file = collections.defaultdict(list)
    for p in places.values():
        by_file[p['file']].append(p)
    out = []
    seen = set()
    for k, p in places.items():
        r = by_key.get(k)
        row = {'file': p['file'], 'function': p['function'], 'base': p['base'], 'offset': p['offset'],
               'type': p['type'], 'class': p['class'], 'struct': p['struct'], 'note': ''}
        if r:
            for c in ('type', 'class', 'struct', 'note'):
                if r.get(c):
                    row[c] = r[c]
            row['note'] = re.sub(r'( \| )?gone from the source$', '', row['note'])
            seen.add(k)
        row['accesses'] = p['accesses']
        row['state'] = state_of(row, p, types)
        out.append(row)
    # the R09a rows (no class yet): their type/note go to the places they name; the unmatched stay for review
    unmatched = []
    rowmap = dict(((r['file'], r['function'], r['base'], r['offset']), r) for r in out)
    for r in old_r09a:
        hits = old_match(r, by_file)
        if not hits:
            unmatched.append(r)
            continue
        for p in hits:
            row = rowmap[(p['file'], p['function'], p['base'], p['offset'])]
            if r.get('type') and not row.get('r09a'):
                row['type'] = r['type']
            if r.get('note') and r['note'] not in row['note']:
                row['note'] = (row['note'] + ' | ' if row['note'] else '') + r['note']
            row['r09a'] = True
    for r in unmatched:
        r = dict(r)
        r['accesses'] = 0
        r['class'], r['struct'], r['state'], why = r09a_class(r, block, types)
        if why and why not in r.get('note', ''):
            r['note'] = why + (' | ' + r['note'] if r.get('note') else '')
        out.append(r)
    # rows classified before that the source no longer has (or never had: the R09a ones without a raw access)
    for k, r in by_key.items():
        if k in seen or k in places:
            continue
        r = dict(r)
        r['accesses'] = 0
        if r.get('note', '').startswith('R09a with no raw access'):
            # no access of the scan: a state set by hand (done, n/a) stays; else the guess from the class
            if r.get('state') not in ('done', 'n/a'):
                r['state'] = r09a_class(r, block, types)[2] if r.get('class') in ('block', 'review') else \
                    r.get('state', 'review')
            if r.get('class') == 'false positive':
                r['state'] = 'n/a'
            out.append(r)
            continue
        if not re.sub(r'( \| )?gone from the source$', '', r.get('note', '')):
            continue            # nothing written by hand: the place is gone, the row goes
        if r.get('state') not in ('done', 'n/a'):     # a state set by hand stays
            r['state'] = 'review' if r.get('class') != 'false positive' else 'n/a'
        if 'gone from the source' not in r.get('note', ''):
            r['note'] = (r['note'] + ' | ' if r.get('note') else '') + 'gone from the source'
        out.append(r)
    out.sort(key=lambda r: (r['file'], r['function'], r['base'], r['offset']))
    return out, unmatched


def state_of(row, p, types=None):
    if row['class'] == 'false positive':
        return 'n/a'
    if p['state_auto'] == 'done':
        return 'done'
    if p['form'] == 'embedding':
        # done when the struct of the row (the container, set by hand) declares the embedded type at that offset
        s0 = p['sites'][0]
        emb, cont = s0.struct, row.get('struct', '')
        if types and cont in types.slots and emb in types.slots and cont != emb and s0.const is not None:
            first = min(types.slots[emb])
            if s0.const + first in types.slots[cont]:
                return 'done'
        return 'pending'
    return 'pending' if row['class'] != 'review' else 'review'


def want(files):
    out = set()
    names = [os.path.basename(p) for p in sources()]
    for f in files:
        f = os.path.basename(f.replace('\\', '/'))
        m = re.match(r'^seg(\d{3})$', f)
        hit = [n for n in names if (m and n.startswith(f + '_')) or n == f or n == f + '.c']
        if not hit:
            sys.exit('ptr64_scan: no source matches %s' % f)
        out |= set(hit)
    return out


def summary(rows, title):
    by = collections.Counter((r['class'], r['state']) for r in rows)
    acc = collections.Counter()
    for r in rows:
        acc[(r['class'], r['state'])] += int(r.get('accesses') or 0)
    print(title)
    print('  %-16s %-9s %7s %8s' % ('class', 'state', 'places', 'accesses'))
    for (c, e), n in sorted(by.items()):
        print('  %-16s %-9s %7d %8d' % (c, e, n, acc[(c, e)]))
    st = collections.Counter(r['state'] for r in rows)
    print('  total: %d places; %s' % (len(rows), ', '.join('%s %d' % kv for kv in sorted(st.items()))))


def main(argv):
    try:
        sys.stdout.reconfigure(encoding='utf-8')
    except Exception:
        pass
    if not argv or argv[0] not in ('scan', 'update', 'check', 'list'):
        print(__doc__)
        return 2
    cmd, files = argv[0], want(argv[1:]) if len(argv) > 1 else None
    sites, block, types = scan_all(files if cmd in ('scan', 'list') else None)
    places = build_places(sites, block)
    rows, unmatched = merge(places, read_slots(), block, types)
    if cmd == 'scan':
        forms = collections.Counter(s.form for s in sites)
        print('ptr64_scan: %d sites (%s) in %d places' % (len(sites), ', '.join('%s %d' % kv for kv in
                                                                               sorted(forms.items())), len(places)))
        summary([r for r in rows if not files or r['file'] in files], 'by class and state:')
        return 0
    if cmd == 'list':
        rstate = dict(((r['file'], r['function'], r['base'], r['offset']), r['state']) for r in rows)
        for s in sites:
            if site_state(s, block) == 'done' or rstate.get(place_key(s)) in ('done', 'n/a'):
                continue
            print('%s:%d\t%s\t%s\t%s\t%s\t%s\t%s' % (s.file, s.line, s.func, s.form, s.base, s.off, s.cls,
                                                     s.struct))
        return 0
    if cmd == 'update':
        write_slots(rows)
        print('ptr64_scan: slots.tsv written: %d places (%d rows of R09a with no raw access in the source)'
              % (len(rows), len(unmatched)))
        summary(rows, 'by class and state:')
        return 0
    # check: from the source, against the file
    old = read_slots()
    sel = [r for r in rows if not files or r['file'] in files]
    summary(sel, 'ptr64_scan check%s (%d segment sources):' % (' (' + ', '.join(sorted(files)) + ')' if files else '',
                                                               len(game_sources())))
    key = lambda r: (r['file'], r['function'], r['base'], r['offset'], r['state'], r.get('class', ''))
    if sorted(map(key, old)) != sorted(map(key, rows)):
        print('ptr64_scan: slots.tsv is not up to date with the source (run update)')
    left = sum(1 for r in sel if r['state'] in ('pending', 'review'))
    if left:
        print('ptr64_scan: %d places left' % left)
        return 1
    print('ptr64_scan: OK, no place pending')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
