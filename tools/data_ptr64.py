#!/usr/bin/env python3
"""data_ptr64.py: the pointers of the data block on x86-64 (spec R09b T05, D21/D31).

The block nfs4_data_org keeps the i686 layout, with a 4-byte marker where a pointer was, and the pointers live in a
mirror of the block:
  nfs4_data_ptr   one 8-byte place for each address of the block, at twice its offset: the pointer of the block
                  word at nfs4_data_org + off is at (char *)nfs4_data_ptr + 2 * off. Any word can be a pointer
                  slot, two names of the same word find the same slot, and a run of pointer words is a run of
                  8-byte places (((char **)&name)[i] keeps working). It is .bss (9.6 MB, untouched pages cost
                  nothing); the pointers that the original initializes are copied there by nfs4_data_ptr_init(),
                  first thing in main();
  nfs4_obj_<name> the objects of a struct with pointers that the block holds (g_cars, g_menu_entries, the RList
                  buckets...), with the x86-64 layout of their type: the block keeps their i686 bytes as markers.
The names of nfs4_data_fields.h that are a pointer word (a field of pointer type, a name of pointer type, or a name
of symbols/ptr64/data_ptr.tsv: an int of the original that holds a pointer) read the mirror; on x86-64 their int
types become intptr_t/uintptr_t, so that writing 0 clears the whole pointer. The names of the objects read the
objects. ptr64.h has the two ways back and forth for the accesses past a name: PSLOT_DATA(p) (a block address that
holds a pointer -> its place in the mirror) and NFS4_BLK(name) (the block address of a name, for the data that is
not a pointer around a pointer word).

This tool edits the sources that carry the layout and writes the generated ones:
  src/include/data/nfs4_data_struct.h  the pointer fields as NFS4_PF/NFS4_PFA, the objects as NFS4_OF (markers);
  src/data/nfs4_data.c             the initializers of the pointer fields as NFS4PI/NFS4PIA (0: the value
                                   goes to the mirror);
  src/include/data/nfs4_data_ptr.h  (generated) the mirror, the objects and the names;
  src/data/nfs4_data_ptr.c         (generated) the mirror, the objects and nfs4_data_ptr_init().
The other branch, the block of the i686 build, went with spec A07 (the tag i686-final).
Usage: python -I tools/data_ptr64.py apply | check"""
import collections
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
STRUCT_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_struct.h')
FIELDS_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_fields.h')
DATA_C = os.path.join(ROOT, 'src', 'data', 'nfs4_data.c')
PTR_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data_ptr.h')
PTR_C = os.path.join(ROOT, 'src', 'data', 'nfs4_data_ptr.c')
LIST = os.path.join(ROOT, 'symbols', 'ptr64', 'data_ptr.tsv')
GLOBALS_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_globals.h')
TYPES_H = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_types.h')
BASE = 0x58f000
SIZE = 0x48f400

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ptr64_scan as P                                             # noqa: E402  (the C text helpers)

PTR_WORD = {'HANDLE', 'HWND', 'HDC', 'HINSTANCE', 'HMODULE', 'HKEY', 'HMENU', 'HICON', 'HCURSOR', 'HBRUSH', 'HFONT',
            'HGDIOBJ', 'HBITMAP', 'HPALETTE', 'HGLOBAL', 'LPVOID', 'PVOID', 'LPSTR', 'LPCSTR', 'FARPROC', 'WNDPROC',
            'SOCKET', 'uintptr_t', 'intptr_t'}
INT_LIKE = {'int': 'intptr_t', 'signed int': 'intptr_t', 'long': 'intptr_t', 'unsigned int': 'uintptr_t',
            'unsigned long': 'uintptr_t', 'unsigned': 'uintptr_t'}


def rd(p):
    with open(p, encoding='utf-8', newline='') as f:
        return f.read()


def wr(p, text):
    with open(p, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


# ------------------------------------------------------------------------------------------------- the struct

FIELD_RE = re.compile(r'^(?P<ind>\s+)(?P<type>.+?)\s*(?P<name>\w+)(?:\[(?P<n>[^\]]+)\])?;(?P<rest>.*)$')
WRAP_RE = re.compile(r'^(?P<ind>\s+)NFS4_(?P<k>PF|PFA|PFT|OF)\((?P<args>[^)]*)\);(?P<rest>.*)$')


class Field:
    __slots__ = ('idx', 'name', 'type', 'n', 'addr', 'size', 'kind', 'line')


def parse_struct(text, types):
    """The fields of struct nfs4_data_t in order: name, type, count, address, size, kind (ptr, obj, data)."""
    a0 = text.index('struct nfs4_data_t {')
    a1 = text.index('\n};', a0)
    lines = text[a0:a1].split('\n')[1:]
    at = dict((f, int(a, 16)) for f, a in re.findall(r'^NFS4_AT\((\w+), (0x[0-9a-f]+)\)', rd(DATA_C), re.M))
    tdefs = struct_tdefs()
    ptdefs = P.ptr_typedefs()
    out = []
    for ln in lines:
        s = ln.strip()
        if not s or s.startswith('#'):
            continue
        f = Field()
        f.line = ln
        m = WRAP_RE.match(ln)
        if m:
            args = [x.strip() for x in m.group('args').split(',')]
            f.type, f.name = args[0], args[1]
            f.n = args[2] if m.group('k') in ('PFA', 'PFT') else None
            f.kind = 'obj' if m.group('k') == 'OF' else 'ptr'
        else:
            m = FIELD_RE.match(ln)
            if not m:
                raise SystemExit('data_ptr64: field not understood: %r' % ln)
            f.type, f.name, f.n = m.group('type').strip(), m.group('name'), m.group('n')
            f.kind = 'ptr' if f.type.endswith('*') else 'data'
            if f.type in ptdefs:
                f.kind, f.n = 'ptr', str(ptdefs[f.type])
            et = tdefs.get(f.type, (f.type, 1))[0]
            if f.kind == 'data' and et in types.size:
                f.kind = 'obj'
        a = at.get(f.name)
        if a is None:
            mm = re.match(r'^[a-z]_([0-9a-f]{6})$', f.name)
            if not mm:
                raise SystemExit('data_ptr64: no address for %s' % f.name)
            a = int(mm.group(1), 16)
        f.addr = a
        f.idx = len(out)
        out.append(f)
    for k, f in enumerate(out):
        f.size = (out[k + 1].addr if k + 1 < len(out) else BASE + SIZE) - f.addr
    return out


def obj_elem(f, types):
    """(element type, count, i686 element size) of an object field."""
    t, cnt = struct_tdefs().get(f.type, (f.type, None))
    es = types.size[t]
    return t, cnt, es


def struct_tdefs():
    """The typedefs of nfs4_globals.h of a struct or an array of one: name -> (type, count or None)."""
    g = rd(GLOBALS_H)
    out = dict((n, (t, int(c, 0))) for t, n, c in re.findall(r'^typedef (\w+) (\w+)\[(0x[0-9a-f]+|\d+)\];', g, re.M))
    out.update((n, (t, None)) for t, n in re.findall(r'^typedef (\w+) (\w+);', g, re.M))
    return out


def struct_text(text, fields, objs):
    """The struct header with the pointer fields and the objects wrapped (idempotent)."""
    by_line = {}
    for f in fields:
        if f.kind == 'ptr' and not WRAP_RE.match(f.line):
            m = FIELD_RE.match(f.line)
            t = re.sub(r'\s*\*', ' *', m.group('type')).replace('  ', ' ').strip()
            if not t.endswith('*'):
                new = '%sNFS4_PFT(%s, %s, %s);%s' % (m.group('ind'), m.group('type').strip(), f.name, f.n,
                                                    m.group('rest'))
            elif m.group('n'):
                new = '%sNFS4_PFA(%s, %s, %s);%s' % (m.group('ind'), t, f.name, m.group('n'), m.group('rest'))
            else:
                new = '%sNFS4_PF(%s, %s);%s' % (m.group('ind'), t, f.name, m.group('rest'))
            by_line[f.line] = new
        elif f.kind == 'obj' and not WRAP_RE.match(f.line):
            m = FIELD_RE.match(f.line)
            by_line[f.line] = '%sNFS4_OF(%s, %s, 0x%x);%s' % (m.group('ind'), f.type, f.name, f.size,
                                                              m.group('rest'))
    a0 = text.index('struct nfs4_data_t {')
    a1 = text.index('\n};', a0)
    body = '\n'.join(by_line.get(ln, ln) for ln in text[a0:a1].split('\n'))
    text = text[:a0] + body + text[a1:]
    macros = '''/* spec R09b (D21/D31, tools/data_ptr64.py): a pointer field is a 4-byte marker and an object of a
   struct with pointers is its i686 bytes; the pointers live in the mirror nfs4_data_ptr and the objects in
   nfs4_obj_<name> (nfs4_data_ptr.h) */
#define NFS4_PF(T, f)       unsigned int f
#define NFS4_PFA(T, f, n)   unsigned int f[n]
#define NFS4_PFT(T, f, n)   unsigned int f[n]
#define NFS4_OF(T, f, n)    unsigned char f[n]

'''
    if 'define NFS4_PF(' not in text:
        text = text.replace('#pragma pack(push, 1)\n', macros + '#pragma pack(push, 1)\n', 1)
    return text


# ------------------------------------------------------------------------------------------------- the initializer

INIT_HEAD = 'const struct nfs4_data_init_t nfs4_data_init = {'     # the initialized part (spec A05)
obj_init = {}                           # object -> its initializer (without pointers)


def init_items(text):
    """(start, end) of each item of nfs4_data_init (the values of nfs4_data_org), in the file."""
    a = text.index(INIT_HEAD) + len(INIT_HEAD)
    b = text.index('\n};', a)
    blank = P.blank(text[a:b])
    out, depth, start = [], 0, 0
    for i, ch in enumerate(blank):
        if ch in '({[':
            depth += 1
        elif ch in ')}]':
            depth -= 1
        elif ch == ',' and depth == 0:
            out.append((a + start, a + i))
            start = i + 1
    if blank[start:].strip():
        out.append((a + start, a + len(blank)))
    return out


def unwrap(item):
    s = item.strip()
    m = re.match(r'^NFS4PIA?\((.*)\)$', s, re.S)
    return m.group(1).strip() if m else s


def data_text(text, fields):
    """nfs4_data.c with the initializers of the pointer fields wrapped (idempotent); also the list of the values
    for the mirror: (offset, expression)."""
    items = init_items(text)
    obj_init.clear()
    if len(items) > len(fields):
        raise SystemExit('data_ptr64: more initializers (%d) than fields (%d)' % (len(items), len(fields)))
    values = []
    edits = []
    for f, (s, e) in zip(fields, items):
        raw = text[s:e]
        if f.kind == 'obj':
            v = unwrap(raw)
            if v in ('{0}', '0', '{{0}}'):
                continue
            if re.search(r'NFS4D|NFS4CD|[A-Za-z_]\w*\s*\)|\(\s*void', v):
                raise SystemExit('data_ptr64: the object %s has pointers in its initializer: %s' % (f.name, v[:60]))
            # an object initialized without pointers: the same initializer in the object, a marker in the block
            obj_init[f.name] = v
            lead = raw[:len(raw) - len(raw.lstrip())]
            new = '%sNFS4PIA(%s)' % (lead, v)
            if raw.rstrip() != new.rstrip():
                edits.append((s, e, new + raw[len(raw.rstrip()):]))
            continue
        if f.kind != 'ptr':
            continue
        lead = raw[:len(raw) - len(raw.lstrip())]
        v = unwrap(raw)
        if f.n:
            elems = [x.strip() for _, x in P.split_top(P.blank(v.strip()[1:-1]), ',')]
            # the values from the real text (blank() emptied the strings, and there are none in a pointer)
            inner = v.strip()[1:-1]
            pos, real = 0, []
            for el in elems:
                k = inner.index(el, pos) if el else pos
                real.append(inner[k:k + len(el)])
                pos = k + len(el)
            for k, x in enumerate(real):
                if x and x != '0':
                    values.append((f.addr - BASE + 4 * k, x))
            new = '%sNFS4PIA(%s)' % (lead, v)
        else:
            if v != '0':
                values.append((f.addr - BASE, v))
            new = '%sNFS4PI(%s)' % (lead, v)
        if raw.rstrip() != new.rstrip():
            edits.append((s, e, new + raw[len(raw.rstrip()):]))
    for s, e, new in reversed(edits):
        text = text[:s] + new + text[e:]
    macros = '''/* spec R09b (D21/D31, tools/data_ptr64.py): the initializer of a pointer field: the field is a
   marker (0) and the value goes to the mirror (nfs4_data_ptr.c) */
#define NFS4PI(x)       0
#define NFS4PIA(...)    {0}

'''
    if 'define NFS4PI(' not in text:
        anchor = '#define NFS4CD(a)'
        k = text.index(anchor)
        k = text.index('\n', k) + 1
        text = text[:k] + '\n' + macros.rstrip('\n') + '\n' + text[k:]
    return text, values


# ------------------------------------------------------------------------------------------------- the names

def ptrish(t):
    t = t.strip()
    return t.endswith('*') or t in PTR_WORD or bool(re.search(r'\(\s*\*', t))


def names(fields, extra, types, objs, absorbed):
    """The names of nfs4_data_fields.h, classified: name -> (kind, T, block offset, field, o)."""
    byname = dict((f.name, f) for f in fields)
    ptrs = set()
    for f in fields:
        if f.kind == 'ptr':
            for k in range(int(f.n, 0) if f.n else 1):
                ptrs.add(f.addr - BASE + 4 * k)
    out = collections.OrderedDict()
    for name, form, args in re.findall(r'^#define (\w+) (NFS4F[DCI])\(([^)]*)\)', rd(FIELDS_H), re.M):
        if form == 'NFS4FI':
            t, base, o = [x.strip() for x in args.rsplit(',', 2)]
            if base not in out:
                continue
            bk = out[base]
            f, o = bk[3], bk[4] + int(o, 0)
        else:
            t, fld = [x.strip() for x in args.rsplit(',', 1)]
            f, o = byname.get(fld), 0
            if f is None:
                continue
            if f.name in absorbed:
                f, o = absorbed[f.name]
        off = f.addr - BASE + o
        if f.kind == 'obj':
            kind = 'obj'
        elif name in getattr(read_list, 'block', ()):
            kind = 'data'
        elif name in extra or ptrish(t) or (off in ptrs and o == 0 and (f.size == 4 or f.kind == 'ptr')):
            # an int name over a pointer word is read through the mirror only when its field is that one word or all
            # pointers: the name of a table or a record of the block (int DAT_005b7c94 of {name, x, y}) stays a
            # block address, and the pointer of its first word goes through PSLOT_DATA
            kind = 'ptr'
        else:
            kind = 'data'
        out[name] = (kind, t, off, f, o)
    return out, ptrs


def name_expr(name, kind, t, off, f, o, objs, types):
    if kind == 'ptr':
        tt = INT_LIKE.get(re.sub(r'\s+', ' ', t), t)
        return 'NFS4FP(%s, 0x%x)' % (tt, off)
    # an object: the element and the place in it
    et, cnt, es, _ = objs[f.name]
    k, r = divmod(o, es)
    if o == 0:
        return '(*(%s *)&nfs4_obj_%s)' % (t, f.name)
    base = '(char *)&nfs4_obj_%s + %d * P64S_%s' % (f.name, k, et) if k else '(char *)&nfs4_obj_%s' % f.name
    if r == 0 and re.sub(r'\s+', '', t) == et:
        return '(*(%s *)(%s))' % (t, base)     # a whole element (g_overlay_list, the last RList): not its +0 pointer
    if r in types.slots.get(et, ()):
        return '(*(%s *)((char *)(%s) + P64_%s_0x%x))' % (t, base, et, r)
    return '(*(%s *)((%s) + 0x%x))' % (t, base, r)


def read_list():
    """data_ptr.tsv: the names that hold a pointer (type pointer), the counts of the objects (type object) and the
    names that stay block addresses although their first word is a pointer (type block: the base of a table); the
    names whose initial pointers point to pointer words of the block, which then point to their places in the mirror
    (type mirror: a table of FILE ** of seg041, spec R09b T10); the ranges of the block (type body, n = the bytes from
    the name) whose pointers into an object keep the i686 offset in the object, not the x86-64 place of a pointer slot
    (the field table of seg079: the offset of a field, which is a pointer in one MenuEntry variant and a short in
    another, spec R09b T11)."""
    ptrs, counts = collections.OrderedDict(), {}
    read_list.block = set()             # type block: a name that stays a block address (the base of a table)
    read_list.mirror = set()            # type mirror: its initial pointers go to the mirror
    read_list.body = []                 # type body: (name, bytes)
    if not os.path.exists(LIST):
        return ptrs, counts
    for ln in rd(LIST).split('\n')[1:]:
        if not ln.strip() or ln.startswith('#'):
            continue
        v = (ln.split('\t') + ['', '', ''])[:4]
        if v[1] == 'object':
            counts[v[0]] = int(v[2], 0)
        elif v[1] == 'block':
            read_list.block.add(v[0])
        elif v[1] == 'mirror':
            read_list.mirror.add(v[0])
        elif v[1] == 'body':
            read_list.body.append((v[0], int(v[2], 0)))
        else:
            ptrs[v[0]] = v[3]
    return ptrs, counts


def gen_header(nm, objs, types):
    lines = ['/* nfs4_data_ptr.h: generated by tools/data_ptr64.py apply. Do not edit.',
             '   The data block on x86-64 with the layout (spec R09b, D21/D31): the mirror nfs4_data_ptr, with the',
             '   pointer of the block word at nfs4_data_org + off at (char *)nfs4_data_ptr + 2 * off, the objects of a',
             '   struct with pointers (nfs4_obj_<name>, the x86-64 layout of their type) and the names that read them.',
             '   Included at the end of nfs4_data_fields.h. */',
             '#ifndef NFS4_DATA_PTR_H', '#define NFS4_DATA_PTR_H', '#include <stdint.h>', '',
             'extern void *nfs4_data_ptr[];',
             '#define NFS4FP(T, off)  (*(T *)((uintptr_t)nfs4_data_ptr + 2 * (off)))', '']
    for name, (et, cnt, es, size) in objs.items():
        lines.append('extern %s nfs4_obj_%s%s;' % (et, name, '[%d]' % cnt if cnt else ''))
    lines += ['', '#ifndef NFS4_DATA_NO_NAMES']
    for name, (kind, t, off, f, o) in nm.items():
        if kind == 'data':
            continue
        lines.append('#undef %s' % name)
        lines.append('#define %s %s' % (name, name_expr(name, kind, t, off, f, o, objs, types)))
    lines += ['#endif', '', '#endif', '']
    return '\n'.join(lines)


def obj_target(off, v, fields, objs, types, absorbed, ptrs):
    """A value NFS4D(a) whose a is inside an object of the block: the same place in the object (the element by
    P64S, a pointer field by its P64 constant); of a name of type mirror: the place of the pointer word a in the
    mirror (spec R09b T10: g_cdb_table_file_ptrs points to the FILE * of g_cdb_file_players); other values as they
    are (a pointer to a record of the block stays a block address, even when the record starts with a pointer). In a
    range of type body the offset in the object stays the i686 one (spec R09b T11)."""
    m = re.match(r'^(\([^()]*\*\s*\))?\s*NFS4D\((0x[0-9a-f]+)\)$', v.strip())
    a = int(m.group(2), 16) if m else None
    holder = next((f for f in fields if f.addr <= BASE + off < f.addr + f.size), None)
    if holder is not None and holder.name in read_list.mirror:
        if a is None or a - BASE not in ptrs:
            raise SystemExit('data_ptr64: %s (type mirror) has a value that is not a pointer word of the block: %s'
                             % (holder.name, v))
        return '%s((char *)nfs4_data_ptr + 2 * 0x%x)' % (m.group(1) or '', a - BASE)
    if not m:
        return v
    body = False
    for bname, n in read_list.body:
        bf = next(x for x in fields if x.name == bname)
        body = body or bf.addr <= BASE + off < bf.addr + n
    for name, (et, cnt, es, size) in objs.items():
        f = next(x for x in fields if x.name == name)
        if f.addr <= a < f.addr + size:
            k, r = divmod(a - f.addr, es)
            place = 'P64_%s_0x%x' % (et, r) if r in types.slots.get(et, ()) and not body else '0x%x' % r
            return '%s((char *)&nfs4_obj_%s + %d * P64S_%s + %s)' % (m.group(1) or '', name, k, et, place)
    return v


def gen_c(values, objs):
    lines = ['/* nfs4_data_ptr.c: generated by tools/data_ptr64.py apply. Do not edit.',
             '   The pointers of the data block on x86-64 with the layout (spec R09b, D21/D31): the mirror, the',
             '   objects of a struct with pointers and the pointers that the original initializes, copied to the',
             '   mirror by nfs4_data_ptr_init() (first thing in main), which first copies the initialized part of the',
             '   block (spec A05: nfs4_data_init, nfs4_data.c; the block itself is all .bss). */',
             '#include <stddef.h>',
             '#include <stdlib.h>',
             '#include <string.h>',
             '#define NFS4_DATA_NO_NAMES',
             '#include "nfs4_data.h"', '',
             '#define NFS4D(a)    ((void *)((char *)&nfs4_data_org + ((a) - 0x58f000UL)))',
             'extern const char nfs4_cdata[];',
             'extern const char nfs4_data_init[];         /* NFS4_DATA_INIT_SIZE bytes */',
             '#define NFS4CD(a)   ((void *)((char *)nfs4_cdata + ((a) - 0x589990UL)))', '',
             '__attribute__((aligned(16))) void *nfs4_data_ptr[0x%x];   /* 2 * the block, 8 bytes per word */'
             % (2 * SIZE // 8), '']
    for name, (et, cnt, es, size) in objs.items():
        init = ' = %s' % obj_init[name] if name in obj_init else ''
        lines.append('__attribute__((aligned(16))) %s nfs4_obj_%s%s%s;' % (et, name, '[%d]' % cnt if cnt else '',
                                                                       init))
    lines += ['', '/* the functions the block points to (their declarations of nfs4_data.c) */', 'FUNCS_HERE', '',
              'static const struct { unsigned int off; const void *v; } init[] = {']
    for off, v in values:
        lines.append('    {0x%x, (const void *)(%s)},' % (off, v))
    lines += ['};', '',
              'void nfs4_data_ptr_init(void)',
              '{',
              '    unsigned int i;',
              '    memcpy(&nfs4_data_org, nfs4_data_init, NFS4_DATA_INIT_SIZE);',
              '    for (i = 0; i < sizeof(init) / sizeof(init[0]); i++)',
              '        *(const void **)((char *)nfs4_data_ptr + 2 * init[i].off) = init[i].v;',
              '}', '',
              '/* PSLOT, PSLOTN, PFIELD (ptr64.h, nfs4_types.h): the pointer at i686 offset off of the object p;',
              '   x64 is its place by the distance of the type, for an object outside the block */',
              'void *nfs4_pslot(void *p, unsigned int off, unsigned int x64)',
              '{',
              '    char *b = (char *)&nfs4_data_org;',
              '    if ((char *)p >= b && (char *)p < b + sizeof(nfs4_data_org))',
              '        return (char *)nfs4_data_ptr + 2 * ((char *)p + off - b);',
              '    return (char *)p + x64;',
              '}', '',
              '/* PCOPY (ptr64.h): a whole object, the body and every pointer (slots: i686 offset, x86-64 place) */',
              'void nfs4_pcopy(void *d, const void *s, unsigned int n, const unsigned int *slots)',
              '{',
              '    memmove(d, s, n);',
              '    for (; slots[0] != 0xffffffff; slots += 2)',
              '        *(void **)nfs4_pslot(d, slots[0], slots[1]) =',
              '            *(void **)nfs4_pslot((void *)s, slots[0], slots[1]);',
              '}', '',
              '/* PCLEARED (ptr64.h): the pointers of an object cleared by a memset of its i686 size */',
              'void nfs4_pcleared(void *p, const unsigned int *slots)',
              '{',
              '    for (; slots[0] != 0xffffffff; slots += 2)',
              '        *(void **)nfs4_pslot(p, slots[0], slots[1]) = 0;',
              '}', '',
              '/* ELINK, ELIST_SLOT (ptr64.h, D34): the side tables of the generic lists (seg411 elist). On x86-64 the link',
              '   of a node and the five pointers of a list header (head, tail, key fn, user, critical section) live here,',
              '   by the address of the node or of the list, so nodes and lists keep the bytes of the i686 everywhere (in',
              '   the data block, in typed objects of i686 layout, in C structs). Open addressing, linear probing, no',
              '   deletion (a node or a list writes its places before reading them); one lock for both tables. */',
              'typedef struct { const void *key; void **cell; } NfsSide;     /* the cell never moves (other threads grow the table) */',
              'typedef struct { NfsSide *e; size_t n, used; int nv; } NfsSideTab;',
              'static NfsSideTab nfs4_elink_tab = { NULL, 0, 0, 1 }, nfs4_elist_tab = { NULL, 0, 0, 5 };',
              'static volatile char nfs4_side_lock;',
              '',
              'static size_t nfs4_side_hash(const void *k, size_t n)',
              '{',
              '    unsigned long long h = (unsigned long long)(size_t)k * 0x9e3779b97f4a7c15ULL;',
              '    return (size_t)(h >> 20) & (n - 1);',
              '}',
              '',
              'static void **nfs4_side_get(NfsSideTab *t, const void *key)',
              '{',
              '    size_t i;',
              '    while (__atomic_test_and_set(&nfs4_side_lock, __ATOMIC_ACQUIRE))',
              '        ;',
              '    if (t->n == 0 || (t->used + 1) * 10 > t->n * 7) {',
              '        size_t on = t->n, j, nn = on ? on * 2 : 4096;',
              '        NfsSide *oe = t->e, *ne = (NfsSide *)calloc(nn, sizeof(NfsSide));',
              '        if (ne == NULL)',
              '            abort();',
              '        for (j = 0; j < on; j++)',
              '            if (oe[j].key != NULL) {',
              '                for (i = nfs4_side_hash(oe[j].key, nn); ne[i].key != NULL; i = (i + 1) & (nn - 1))',
              '                    ;',
              '                ne[i] = oe[j];',
              '            }',
              '        free(oe);',
              '        t->e = ne;',
              '        t->n = nn;',
              '    }',
              '    for (i = nfs4_side_hash(key, t->n); t->e[i].key != NULL && t->e[i].key != key; i = (i + 1) & (t->n - 1))',
              '        ;',
              '    if (t->e[i].key == NULL) {',
              '        t->e[i].cell = (void **)calloc((size_t)t->nv, sizeof(void *));',
              '        if (t->e[i].cell == NULL)',
              '            abort();',
              '        t->e[i].key = key;',
              '        t->used++;',
              '    }',
              '    {',
              '        void **c = t->e[i].cell;',
              '        __atomic_clear(&nfs4_side_lock, __ATOMIC_RELEASE);',
              '        return c;',
              '    }',
              '}',
              '',
              'void **nfs4_elink(const void *node)',
              '{',
              '    return nfs4_side_get(&nfs4_elink_tab, node);',
              '}',
              '',
              'void **nfs4_elist_side(const void *list)',
              '{',
              '    return nfs4_side_get(&nfs4_elist_tab, list);',
              '}', '',
              '/* PSLOT_BUF, BUF_DROP, BUF_MOVE (ptr64.h, D36): the side vectors of the buffers with the layout of a file in',
              '   which the game writes pointers (track blob, engine tables, sound banks, models). A vector belongs to the',
              '   buffer that starts at `base` and has a place of 8 bytes for each word; it grows by pages of 4096 places,',
              '   so a place never moves. mem_free drops the vector of the block it frees (seg183). */',
              'typedef struct { const void *key; void ***pages; size_t np; } NfsBuf;',
              'static NfsBuf *nfs4_buf_e;',
              'static size_t nfs4_buf_n, nfs4_buf_used;',
              '',
              'static NfsBuf *nfs4_buf_find(const void *key, int make)',
              '{',
              '    size_t i;',
              '    if (make && (nfs4_buf_n == 0 || (nfs4_buf_used + 1) * 10 > nfs4_buf_n * 7)) {',
              '        size_t on = nfs4_buf_n, j, nn = on ? on * 2 : 256;',
              '        NfsBuf *oe = nfs4_buf_e, *ne = (NfsBuf *)calloc(nn, sizeof(NfsBuf));',
              '        if (ne == NULL)',
              '            abort();',
              '        for (j = 0; j < on; j++)',
              '            if (oe[j].key != NULL) {',
              '                for (i = nfs4_side_hash(oe[j].key, nn); ne[i].key != NULL; i = (i + 1) & (nn - 1))',
              '                    ;',
              '                ne[i] = oe[j];',
              '            }',
              '        free(oe);',
              '        nfs4_buf_e = ne;',
              '        nfs4_buf_n = nn;',
              '    }',
              '    if (nfs4_buf_n == 0)',
              '        return NULL;',
              '    for (i = nfs4_side_hash(key, nfs4_buf_n); nfs4_buf_e[i].key != NULL; i = (i + 1) & (nfs4_buf_n - 1))',
              '        if (nfs4_buf_e[i].key == key)',
              '            return &nfs4_buf_e[i];',
              '    if (!make)',
              '        return NULL;',
              '    nfs4_buf_e[i].key = key;',
              '    nfs4_buf_e[i].pages = NULL;            /* a place freed by nfs4_buf_unlink keeps its old pages (R09b T11) */',
              '    nfs4_buf_e[i].np = 0;',
              '    nfs4_buf_used++;',
              '    return &nfs4_buf_e[i];',
              '}',
              '',
              'void **nfs4_buf_slot(const void *base, ptrdiff_t off)',
              '{',
              '    NfsBuf *b;',
              '    size_t w = (size_t)off >> 2, pg = w >> 12;',
              '    void **slot;',
              '    if (off < 0)',
              '        abort();',
              '    while (__atomic_test_and_set(&nfs4_side_lock, __ATOMIC_ACQUIRE))',
              '        ;',
              '    b = nfs4_buf_find(base, 1);',
              '    if (pg >= b->np) {',
              '        size_t nn = pg + 1;',
              '        void ***np = (void ***)realloc(b->pages, nn * sizeof(void **));',
              '        if (np == NULL)',
              '            abort();',
              '        memset(np + b->np, 0, (nn - b->np) * sizeof(void **));',
              '        b->pages = np;',
              '        b->np = nn;',
              '    }',
              '    if (b->pages[pg] == NULL && (b->pages[pg] = (void **)calloc(4096, sizeof(void *))) == NULL)',
              '        abort();',
              '    slot = &b->pages[pg][w & 4095];',
              '    __atomic_clear(&nfs4_side_lock, __ATOMIC_RELEASE);',
              '    return slot;',
              '}',
              '',
              'static void nfs4_buf_unlink(NfsBuf *b)    /* removes b, keeping the probe chains (backward shift) */',
              '{',
              '    size_t i = (size_t)(b - nfs4_buf_e), j = i, k;',
              '    nfs4_buf_e[i].key = NULL;',
              '    for (;;) {',
              '        j = (j + 1) & (nfs4_buf_n - 1);',
              '        if (nfs4_buf_e[j].key == NULL)',
              '            break;',
              '        k = nfs4_side_hash(nfs4_buf_e[j].key, nfs4_buf_n);',
              '        if ((j > i && (k <= i || k > j)) || (j < i && (k <= i && k > j))) {',
              '            nfs4_buf_e[i] = nfs4_buf_e[j];',
              '            nfs4_buf_e[j].key = NULL;',
              '            i = j;',
              '        }',
              '    }',
              '    nfs4_buf_used--;',
              '}',
              '',
              'void nfs4_buf_drop(const void *base)',
              '{',
              '    NfsBuf *b;',
              '    while (__atomic_test_and_set(&nfs4_side_lock, __ATOMIC_ACQUIRE))',
              '        ;',
              '    b = nfs4_buf_find(base, 0);',
              '    if (b != NULL) {',
              '        size_t p;',
              '        for (p = 0; p < b->np; p++)',
              '            free(b->pages[p]);',
              '        free(b->pages);',
              '        nfs4_buf_unlink(b);',
              '    }',
              '    __atomic_clear(&nfs4_side_lock, __ATOMIC_RELEASE);',
              '}',
              '',
              '/* drops the vectors of every base in [lo, hi): a freed block takes with it the vectors keyed by an address',
              '   inside it, as the sample headers of a sound bank (PSLOT_BUF(hdr, ...), R09b review). The scan stays on a place',
              '   after an unlink: the backward shift only moves into it entries from places not yet passed, or already kept */',
              'void nfs4_buf_drop_range(const void *lo, const void *hi)',
              '{',
              '    size_t i, p;',
              '    while (__atomic_test_and_set(&nfs4_side_lock, __ATOMIC_ACQUIRE))',
              '        ;',
              '    for (i = 0; nfs4_buf_used != 0 && i < nfs4_buf_n;) {',
              '        const char *k = (const char *)nfs4_buf_e[i].key;',
              '        if (k != NULL && k >= (const char *)lo && k < (const char *)hi) {',
              '            for (p = 0; p < nfs4_buf_e[i].np; p++)',
              '                free(nfs4_buf_e[i].pages[p]);',
              '            free(nfs4_buf_e[i].pages);',
              '            nfs4_buf_unlink(&nfs4_buf_e[i]);',
              '        } else {',
              '            i++;',
              '        }',
              '    }',
              '    __atomic_clear(&nfs4_side_lock, __ATOMIC_RELEASE);',
              '}',
              '',
              'void nfs4_buf_copy(const void *dst, const void *src)   /* the vector of dst becomes a copy of the one of src */',
              '{',
              '    NfsBuf *b, *d;',
              '    void ***pages = NULL;',
              '    size_t np = 0, p;',
              '    nfs4_buf_drop(dst);',
              '    while (__atomic_test_and_set(&nfs4_side_lock, __ATOMIC_ACQUIRE))',
              '        ;',
              '    b = nfs4_buf_find(src, 0);',
              '    if (b != NULL && b->np != 0) {',
              '        np = b->np;',
              '        if ((pages = (void ***)calloc(np, sizeof(void **))) == NULL)',
              '            abort();',
              '        for (p = 0; p < np; p++)',
              '            if (b->pages[p] != NULL) {',
              '                if ((pages[p] = (void **)malloc(4096 * sizeof(void *))) == NULL)',
              '                    abort();',
              '                memcpy(pages[p], b->pages[p], 4096 * sizeof(void *));',
              '            }',
              '        d = nfs4_buf_find(dst, 1);',
              '        d->pages = pages;',
              '        d->np = np;',
              '    }',
              '    __atomic_clear(&nfs4_side_lock, __ATOMIC_RELEASE);',
              '}', '',
              '/* PSLOT_RT (ptr64.h): the place of the pointer at an i686 offset known only at run time, by the slot list */',
              'void *nfs4_pslot_rt(void *p, unsigned int off, const unsigned int *slots)',
              '{',
              '    for (; slots[0] != 0xffffffff; slots += 2)',
              '        if (slots[0] == off)',
              '            return nfs4_pslot(p, off, slots[1]);',
              '    return (char *)p + off;     /* not a pointer slot of the type */',
              '}', '',
              '/* PCLEARED_RANGE (ptr64.h): the pointers of an object in n bytes from the i686 offset from, cleared by a memset */',
              'void nfs4_pcleared_range(void *p, unsigned int from, unsigned int n, const unsigned int *slots)',
              '{',
              '    for (; slots[0] != 0xffffffff; slots += 2)',
              '        if (slots[0] >= from && slots[0] - from < n)',
              '            *(void **)nfs4_pslot(p, slots[0], slots[1]) = 0;',
              '}', '',
              '/* PSLOT_DATA, NFS4_BLK (ptr64.h): a block address to its place in the mirror, and back */',
              'void *nfs4_data_pslot(void *p)',
              '{',
              '    return (char *)nfs4_data_ptr + 2 * ((char *)p - (char *)&nfs4_data_org);',
              '}', '',
              '/* DATA_CLEARED, DATA_MOVED (ptr64.h): a memset / a copy of block bytes, done again in the mirror */',
              'void nfs4_data_cleared(void *p, unsigned int n)',
              '{',
              '    memset(nfs4_data_pslot(p), 0, 2 * (size_t)n);',
              '}', '',
              'void nfs4_data_moved(void *d, const void *s, unsigned int n)',
              '{',
              '    memmove(nfs4_data_pslot(d), nfs4_data_pslot((void *)s), 2 * (size_t)n);',
              '}', '',
              'void *nfs4_data_blk(void *p)',
              '{',
              '    char *m = (char *)nfs4_data_ptr;',
              '    if ((char *)p >= m && (char *)p < m + sizeof(nfs4_data_ptr))',
              '        return (char *)&nfs4_data_org + ((char *)p - m) / 2;',
              '    return p;',
              '}', '']
    return '\n'.join(lines)


def funcs_decls(data_c, values):
    """The declarations of nfs4_data.c of the functions the initializers name."""
    used = set()
    for _, v in values:
        used |= set(re.findall(r'\b([a-z_]\w*)\b', v))
    out = []
    for ln in data_c.split('\n'):
        m = re.match(r'^(?:void|int)\s+(?:__stdcall\s+)?(\w+)\(', ln)
        if m and m.group(1) in used:
            out.append(ln)
    return '\n'.join(out)


def layout():
    """What the data block is made of: (the types, the text of the struct, its fields, the names of data_ptr.tsv, the
    fields that belong to an object, the pointer offsets, the names classified (names()), the objects: name ->
    (struct, count or None, i686 size of one, i686 size)). Also for tools/debug/gamedata.py (spec A14)."""
    types = P.load_types()
    st = rd(STRUCT_H)
    fields = parse_struct(st, types)
    extra, counts = read_list()
    objs = collections.OrderedDict()
    absorbed = {}                       # field -> (object field, offset in it)
    for f in fields:
        if f.kind != 'obj' or f.name in absorbed:
            continue
        t, cnt, es = obj_elem(f, types)
        if cnt is None:
            # a single struct of the original followed by its array as bytes (the RList buckets): the array goes on
            # over the anonymous bytes that follow, or over what data_ptr.tsv says
            size, k = f.size, f.idx + 1
            while k < len(fields) and re.match(r'^b_[0-9a-f]{6}$', fields[k].name):
                size += fields[k].size
                k += 1
            if f.name in counts:
                size = counts[f.name] * es
            cnt = size // es if size > es else None
            k = f.idx + 1
            while k < len(fields) and fields[k].addr < f.addr + size:
                absorbed[fields[k].name] = (f, fields[k].addr - f.addr)
                k += 1
        objs[f.name] = (t, cnt, es, (cnt or 1) * es)
    nm, ptrs = names(fields, extra, types, objs, absorbed)
    return types, st, fields, extra, absorbed, ptrs, nm, objs


def build():
    types, st, fields, extra, absorbed, ptrs, nm, objs = layout()
    data_c = rd(DATA_C)
    new_c, values = data_text(data_c, fields)
    missing = [n for n in extra if n not in nm]
    if missing:
        raise SystemExit('data_ptr64: names of data_ptr.tsv that nfs4_data_fields.h does not have: %s'
                         % ', '.join(missing))
    hdr = gen_header(nm, objs, types)
    values = [(o, obj_target(o, v, fields, objs, types, absorbed, ptrs)) for o, v in values]
    c = gen_c(values, objs).replace('FUNCS_HERE', funcs_decls(data_c, values))
    return {STRUCT_H: struct_text(st, fields, objs), DATA_C: new_c, PTR_H: hdr, PTR_C: c}, nm, objs, values


def main(argv):
    if not argv or argv[0] not in ('apply', 'check'):
        print(__doc__)
        return 2
    out, nm, objs, values = build()
    kinds = collections.Counter(k for k, *_ in nm.values())
    print('data_ptr64: %d names in the mirror, %d objects (%s), %d initialized pointers'
          % (kinds['ptr'], len(objs), ', '.join(objs), len(values)))
    if argv[0] == 'check':
        bad = [p for p, t in out.items() if not os.path.exists(p) or rd(p) != t]
        for p in bad:
            print('data_ptr64: %s is not up to date (apply)' % os.path.relpath(p, ROOT))
        return 1 if bad else 0
    for p, t in out.items():
        if not os.path.exists(p) or rd(p) != t:
            wr(p, t)
            print('data_ptr64: wrote %s' % os.path.relpath(p, ROOT))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
