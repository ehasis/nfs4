"""Check and merge the struct proposals of the type agents, and generate the C header.

  python -I tools/merge_types.py check [group ...]   validate proposals (all groups if none given)
  python -I tools/merge_types.py merge group [...]    merge the groups' proposals:
        fields  -> symbols/types/<target>.tsv  (car* groups go into car.tsv; others into <group>.tsv)
        sigs    -> signature column of symbols/names.tsv (existing rows only)
        globals -> symbols/globals.agents.tsv (type/name updated if the address exists, else appended)
  python -I tools/merge_types.py header              regenerate src/include/data/nfs4_types.h

Proposals: notes/nfs4/types/proposals/<group>.fields.tsv, <group>.sigs.tsv, <group>.globals.tsv
(formats in tools/agent_prompts/types.md). Checks run against the merged types plus the proposals of
all groups given, so cross-group references and Car fields spread over carA/carB/carC are validated
together.
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
TYPES = os.path.join(ROOT, 'symbols', 'types')
PROP = os.path.join(TYPES, 'proposals')
NAMES = os.path.join(ROOT, 'symbols', 'names.tsv')
GLOBALS = os.path.join(ROOT, 'symbols', 'globals.agents.tsv')
FIELDS_HDR = 'struct\toffset\ttype\tname\tconfidence\tevidence'
FAMILIES = os.path.join(ROOT, 'symbols', 'ptr64', 'families.tsv')

PRIM = {'int': 4, 'uint': 4, 'short': 2, 'ushort': 2, 'char': 1, 'uchar': 1, 'byte': 1, 'float': 4,
        'double': 8, 'bool': 1, 'longlong': 8, 'undefined1': 1, 'undefined2': 2, 'undefined4': 4,
        'undefined8': 8, 'vec3': 12, 'fnptr': 4, 'void': 0}
C_NAME = {'uchar': 'unsigned char', 'uint': 'unsigned int', 'ushort': 'unsigned short', 'byte': 'unsigned char',
          'longlong': 'long long', 'bool': 'unsigned char', 'undefined1': 'unsigned char',
          'undefined2': 'unsigned short', 'undefined4': 'unsigned int', 'undefined8': 'unsigned long long'}


def read_tsv(path):
    if not os.path.exists(path):
        return None, []
    lines = open(path, encoding='utf-8').read().splitlines()
    if not lines:
        return '', []
    rows = []
    for i, l in enumerate(lines[1:], 2):
        if not l.strip() or l.startswith('#'):
            continue
        rows.append((i, l.split('\t')))
    return lines[0], rows


def type_parts(t):
    t = t.replace(' ', '')
    dims = []
    while t.endswith(']'):
        i = t.rindex('[')
        dims.insert(0, int(t[i + 1:-1], 0))
        t = t[:i]
    ptrs = len(t) - len(t.rstrip('*'))
    return t.rstrip('*'), ptrs, dims


def type_size(t, sizes):
    base, ptrs, dims = type_parts(t)
    if ptrs:
        n = 4
    elif base in PRIM:
        n = PRIM[base]
    elif base in sizes:
        n = sizes[base]
    else:
        raise ValueError('unknown type ' + base)
    for d in dims:
        n *= d
    return n


def load_merged():
    """All rows of symbols/types/*.tsv -> (decl {struct: (size,row)}, fields [(file,line,row)])."""
    decl, fields = {}, []
    for fn in sorted(os.listdir(TYPES)):
        if not fn.endswith('.tsv'):
            continue
        hdr, rows = read_tsv(os.path.join(TYPES, fn))
        for ln, r in rows:
            if r[1] == 'size':
                decl[r[0]] = (int(r[2], 0), fn)
            else:
                fields.append((fn, ln, r))
    return decl, fields


def load_group(g):
    out = {}
    for kind in ('fields', 'sigs', 'globals'):
        out[kind] = read_tsv(os.path.join(PROP, f'{g}.{kind}.tsv'))
    return out


def all_groups():
    gs = set()
    if os.path.isdir(PROP):
        for fn in os.listdir(PROP):
            m = re.match(r'(.+)\.(fields|sigs|globals)\.tsv$', fn)
            if m:
                gs.add(m.group(1))
    return sorted(gs)


def check(groups, quiet=False):
    errs, warns = [], []
    decl, merged_fields = load_merged()
    decl = {k: (v[0], v[1]) for k, v in decl.items()}
    fields = [(f, ln, r) for f, ln, r in merged_fields]
    names = {}
    for l in open(NAMES, encoding='utf-8').read().splitlines()[1:]:
        c = l.split('\t')
        if len(c) > 1:
            names[c[0]] = c
    for g in groups:
        p = load_group(g)
        hdr, rows = p['fields']
        if hdr is None:
            warns.append(f'{g}: no fields file')
            continue
        if hdr != FIELDS_HDR:
            errs.append(f'{g}.fields: bad header {hdr!r}')
        for ln, r in rows:
            if len(r) != 6:
                errs.append(f'{g}.fields:{ln}: {len(r)} columns')
                continue
            if r[1] == 'size':
                if r[0] in decl:
                    errs.append(f'{g}.fields:{ln}: struct {r[0]} already declared in {decl[r[0]][1]}')
                    continue
                try:
                    decl[r[0]] = (int(r[2], 0), f'{g}.fields')
                except ValueError:
                    errs.append(f'{g}.fields:{ln}: bad size {r[2]!r}')
            else:
                fields.append((f'{g}.fields', ln, r))
    sizes = {k: v[0] for k, v in decl.items()}
    by = {}
    for src, ln, r in fields:
        where = f'{src}:{ln} {r[0]}+{r[1]} {r[3]}'
        if r[0] not in sizes:
            errs.append(f'{where}: struct not declared')
            continue
        if not re.fullmatch(r'0x[0-9a-f]+', r[1]):
            errs.append(f'{where}: offset must be lowercase 0x hex')
            continue
        if not re.fullmatch(r'[a-z_][a-z0-9_]*', r[3] or '-'):
            errs.append(f'{where}: name must be lower_snake_case')
        if r[4] not in ('high', 'medium', 'low'):
            warns.append(f'{where}: confidence {r[4]!r}')
        if '\t' in r[5] or len(r[5]) > 260:
            warns.append(f'{where}: long evidence ({len(r[5])})')
        try:
            n = type_size(r[2], sizes)
        except Exception as e:
            errs.append(f'{where}: {e}')
            continue
        if type_parts(r[2])[0].startswith('undefined'):
            warns.append(f'{where}: undefined type')
        off = int(r[1], 16)
        if n <= 0:
            errs.append(f'{where}: zero-size type {r[2]}')
            continue
        if off + n > sizes[r[0]]:
            errs.append(f'{where}: ends at 0x{off + n:x} past size 0x{sizes[r[0]]:x}')
        by.setdefault(r[0], []).append((off, n, where, r[3]))
    for s, lst in by.items():
        lst.sort()
        seen = {}
        for i in range(1, len(lst)):
            if lst[i][0] < lst[i - 1][0] + lst[i - 1][1]:
                errs.append(f'overlap: {lst[i - 1][2]} / {lst[i][2]}')
        for off, n, where, nm in lst:
            if nm in seen:
                errs.append(f'duplicate field name {s}.{nm}: {seen[nm]} / {where}')
            seen[nm] = where
    for g in groups:
        p = load_group(g)
        hdr, rows = p['sigs']
        if hdr is not None:
            if hdr != 'address\tname\tsignature\tevidence':
                errs.append(f'{g}.sigs: bad header {hdr!r}')
            for ln, r in rows:
                where = f'{g}.sigs:{ln} {r[0]}'
                if len(r) != 4:
                    errs.append(f'{where}: {len(r)} columns')
                    continue
                old = names.get(r[0])
                if not old:
                    errs.append(f'{where}: address not in names.tsv')
                    continue
                if old[1] != r[1]:
                    warns.append(f'{where}: name {r[1]} != names.tsv {old[1]}')
                m = re.match(r'.*?(\w+)\s*\((.*)\)\s*$', r[2])
                if not m or m.group(1) != old[1]:
                    errs.append(f'{where}: signature does not name the function {old[1]}: {r[2]}')
                    continue
                for t in re.findall(r'\b([A-Z]\w*)\s*\*', r[2]):
                    if t not in sizes:
                        errs.append(f'{where}: unknown struct {t}')
                oldsig = old[3] if len(old) > 3 else ''
                if oldsig:
                    om = re.match(r'.*?\((.*)\)\s*$', oldsig)
                    na, oa = argc(m.group(2)), argc(om.group(1) if om else '')
                    if na != oa:
                        warns.append(f'{where}: arg count {oa} -> {na} ({r[3][:80]})')
        hdr, rows = p['globals']
        if hdr is not None:
            if hdr != 'address\tname\ttype\tevidence':
                errs.append(f'{g}.globals: bad header {hdr!r}')
            for ln, r in rows:
                where = f'{g}.globals:{ln} {r[0]}'
                if len(r) != 4:
                    errs.append(f'{where}: {len(r)} columns')
                    continue
                try:
                    type_size(r[2], sizes)
                except Exception as e:
                    errs.append(f'{where}: {e}')
    # typed globals (merged + proposed) must not cover another global's address
    gl = {}
    for path in (GLOBALS, os.path.join(ROOT, 'symbols', 'globals.dynimports.tsv')):
        for ln, r in read_tsv(path)[1]:
            gl[int(r[0], 16)] = (r[1], r[2] if len(r) > 2 else '', os.path.basename(path))
    for g in groups:
        for ln, r in load_group(g)['globals'][1]:
            if len(r) == 4:
                gl[int(r[0], 16)] = (r[1], r[2], f'{g}.globals')
    addrs = sorted(gl)
    import bisect
    for a in addrs:
        name, t, src = gl[a]
        if not t or t == 'ptr' or t.startswith('stdcall:'):
            continue
        try:
            n = type_size(t, sizes)
        except Exception:
            continue
        i = bisect.bisect_right(addrs, a)
        inside = [x for x in addrs[i:i + 400] if x < a + n]
        if inside:
            errs.append(f'global {name} 0x{a:x} {t} (0x{n:x} bytes, {src}) covers {len(inside)} other globals, '
                        f'first {gl[inside[0]][0]} 0x{inside[0]:x}')
    if not quiet:
        for w in warns:
            print('warn:', w)
        for e in errs:
            print('ERROR:', e)
        print(f'{len(errs)} errors, {len(warns)} warnings; structs {len(sizes)}, fields {len(fields)}')
    return errs


def argc(s):
    s = s.strip()
    if s in ('', 'void'):
        return 0
    return s.count(',') + 1


def merge(groups):
    if check(groups):
        print('fix errors first')
        return 1
    # fields
    for g in groups:
        hdr, rows = load_group(g)['fields']
        if hdr is None:
            continue
        target = os.path.join(TYPES, ('car' if g.startswith('car') and g != 'cardb' else g) + '.tsv')
        exists = os.path.exists(target)
        with open(target, 'a', encoding='utf-8', newline='\n') as f:
            if not exists:
                f.write(FIELDS_HDR + '\n')
            for ln, r in rows:
                f.write('\t'.join(r) + '\n')
        print(f'{g}: {len(rows)} field rows -> {os.path.relpath(target, ROOT)}')
    # sigs
    lines = open(NAMES, encoding='utf-8').read().splitlines()
    idx = {l.split('\t')[0]: i for i, l in enumerate(lines)}
    for g in groups:
        hdr, rows = load_group(g)['sigs']
        n = 0
        for ln, r in rows:
            c = lines[idx[r[0]]].split('\t')
            while len(c) < 6:
                c.append('')
            c[3] = r[2]
            if c[2] in ('keep', ''):
                c[2] = 'watcall'
            lines[idx[r[0]]] = '\t'.join(c)
            n += 1
        if rows:
            print(f'{g}: {n} signatures -> names.tsv')
    open(NAMES, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    # globals
    glines = open(GLOBALS, encoding='utf-8').read().splitlines()
    gidx = {l.split('\t')[0]: i for i, l in enumerate(glines)}
    for g in groups:
        hdr, rows = load_group(g)['globals']
        upd = add = 0
        for ln, r in rows:
            if r[0] in gidx:
                c = glines[gidx[r[0]]].split('\t')
                c[1], c[2] = r[1], r[2]
                c[4] = (c[4] + ' | ' if len(c) > 4 and c[4] else '') + f'types:{g}: {r[3]}'
                glines[gidx[r[0]]] = '\t'.join(c)
                upd += 1
            else:
                glines.append('\t'.join([r[0], r[1], r[2], f'types:{g}', r[3]]))
                gidx[r[0]] = len(glines) - 1
                add += 1
        if rows:
            print(f'{g}: globals updated {upd}, added {add}')
    open(GLOBALS, 'w', encoding='utf-8', newline='\n').write('\n'.join(glines) + '\n')
    header()
    return 0


def c_decl(t, name):
    base, ptrs, dims = type_parts(t)
    if base == 'vec3':
        base, dims = 'float', [3] + dims
    if base == 'fnptr':
        return f'void (*{name}{"".join(f"[{d}]" for d in dims)})(void)'
    cb = C_NAME.get(base, base if base in PRIM else f'struct {base}')
    return f'{cb} {"*" * ptrs}{name}{"".join(f"[{d}]" for d in dims)}'


def cmt(t):
    """Make text safe inside a C block comment."""
    return t.replace('*/', '* /').replace('/*', '/ *')


def is_ptr_type(t):
    b, p, d = type_parts(t)
    return bool(p) or b == 'fnptr'


def slot_count(t):
    """the 4-byte pointer slots of a pointer field (an array of pointers has one per element)"""
    n = 1
    for d in type_parts(t)[2]:
        n *= d
    return n


def ptr64_layout(sizes, by):
    """The x86-64 layout of spec R09b (D15, D16, D28): every struct keeps its i686 body, with a 4-byte marker where
    each pointer was; the pointers of a type T live in its block, 8 bytes each in the order of their offsets, at a
    distance D_T from the start of the object, the same for a T on its own and for a T embedded in another struct.
    For a type never embedded D_T is the i686 size aligned to 8 (the block is the end of the struct, as C members);
    for an embedded type the block lies past the end of every container that declares it, and each container reserves
    the room of the blocks of its sub-objects after its own.
    Returns {struct: info} for every struct with pointers, own or in an embedded struct:
      own     [(off, field row, k)] its own pointer fields (k: index of the first slot in its block)
      nslots  slots of its own block
      embeds  [(sub, off)] embedded instances (arrays expanded) of a struct with pointers
      D       distance of its block
      total   x86-64 size (PSIZE)
      slots   {i686 offset of a slot (flattened, sub-objects included): x86-64 offset}
      embedded  True if some struct embeds it
    The members of a family (symbols/ptr64/families.tsv: views of the same object) share one block: the slot of
    an i686 offset is the same in every member, by the union of their pointer offsets."""
    al = lambda x: (x + 7) & ~7
    own, embeds, fam_slots, fam_union, fam_size = {}, {}, {}, {}, {}
    for s in sizes:
        k = 0
        own[s] = []
        embeds[s] = []
        for r in sorted(by.get(s, []), key=lambda r: int(r[1], 16)):
            b, p, d = type_parts(r[2])
            off = int(r[1], 16)
            if is_ptr_type(r[2]):
                own[s].append((off, r, k))
                k += slot_count(r[2])
            elif b in sizes:
                cnt = 1
                for x in d:
                    cnt *= x
                for i in range(cnt):
                    embeds[s].append((b, off + i * sizes[b]))
    for ln, r in read_tsv(FAMILIES)[1]:       # families: one block for the union of the pointer offsets
        mem = r[1].split(',')
        for x in mem:
            if x not in sizes:
                sys.exit(f'ptr64: family {r[0]}: no struct {x}')
        union = sorted({off + 4 * e for x in mem for off, rr, _ in own[x] for e in range(slot_count(rr[2]))})
        for x in mem:
            own[x] = [(off, rr, union.index(off)) for off, rr, _ in own[x]]
            fam_slots[x] = len(union)
            fam_union[x] = union
            fam_size[x] = max(sizes[y] for y in mem)    # members of different sizes: the block past the largest
    has = {}

    def has_ptr(s, stack=()):
        if s in has:
            return has[s]
        if s in stack:
            return False
        v = bool(own[s]) or bool(fam_slots.get(s)) or any(has_ptr(b, stack + (s,)) for b, _ in embeds[s])
        has[s] = v
        return v
    withp = sorted(s for s in sizes if has_ptr(s))
    for s in withp:
        embeds[s] = [(b, o) for b, o in embeds[s] if has_ptr(b)]
    embedded = sorted({b for s in withp for b, _ in embeds[s]})
    for b in embedded:
        if embeds[b]:
            sys.exit(f'ptr64: {b} is embedded and embeds {embeds[b][0][0]}: nested embedding not supported yet')
    info = {}
    for s in withp:
        n = fam_slots.get(s, sum(slot_count(r[2]) for _, r, _ in own[s]))
        info[s] = {'own': own[s], 'nslots': n, 'embeds': embeds[s], 'embedded': s in embedded,
                   'D': al(fam_size.get(s, sizes[s])), 'total': None, 'slots': {}}
    # occupied intervals of each container (relative to its start): its body and its own block
    occ = {s: [(0, sizes[s])] + ([(info[s]['D'], info[s]['D'] + 8 * info[s]['nslots'])] if info[s]['nslots'] else [])
           for s in withp if not info[s]['embedded']}
    for b in embedded:                         # each embedded type: the least D clear of every container
        nb = 8 * info[b]['nslots']
        d = al(sizes[b])
        while True:
            bump = None
            for c in occ:
                inst = [o for x, o in embeds[c] if x == b]
                placed = []
                for o in inst:
                    lo, hi = o + d, o + d + nb
                    for a0, a1 in occ[c] + placed:
                        if lo < a1 and a0 < hi:
                            need = a1 - o
                            bump = need if bump is None else max(bump, need)
                    placed.append((lo, hi))
            if bump is None:
                break
            d = al(max(bump, d + 8))
        info[b]['D'] = d
        for c in occ:
            for x, o in embeds[c]:
                if x == b and nb:
                    occ[c].append((o + d, o + d + nb))
    fam_of = {}
    for ln, r in read_tsv(FAMILIES)[1]:
        for x in r[1].split(','):
            fam_of[x] = r[1].split(',')
    for b in embedded:                         # a family with an embedded member: the others share its distance (R09b T08)
        for x in fam_of.get(b, []):
            if x != b and x in info and not info[x]['embedded'] and info[x]['D'] != info[b]['D']:
                if info[b]['D'] < sizes[x]:
                    sys.exit(f'ptr64: family of {b}: its distance 0x{info[b]["D"]:x} is inside {x}')
                info[x]['D'] = info[b]['D']
                occ[x] = [(0, sizes[x]), (info[x]['D'], info[x]['D'] + 8 * info[x]['nslots'])]
    for s in withp:
        i = info[s]
        if i['embedded']:
            i['total'] = i['D'] + 8 * i['nslots']
        else:
            i['total'] = al(max(a1 for _, a1 in occ[s]))
        for off, r, k in i['own']:
            for e in range(slot_count(r[2])):
                i['slots'][off + 4 * e] = i['D'] + 8 * (k + e)
        for k, off in enumerate(fam_union.get(s, [])):    # a family: every pointer offset of the union
            i['slots'].setdefault(off, i['D'] + 8 * k)
    for s in withp:                            # the slots of the sub-objects, by the container
        for b, o in info[s]['embeds']:
            for so, x in info[b]['slots'].items():
                info[s]['slots'][o + so] = o + x
    return info


def c_ptr_to(t):
    """C type of a pointer to a field of type t (for the accessor macros)"""
    return c_decl(t, '(*)')


def header():
    decl, fields = load_merged()
    sizes = {k: v[0] for k, v in decl.items()}
    by = {}
    for f, ln, r in fields:
        by.setdefault(r[0], []).append(r)
    desc = {}
    for fn in sorted(os.listdir(TYPES)):
        if fn.endswith('.tsv'):
            for ln, r in read_tsv(os.path.join(TYPES, fn))[1]:
                if r[1] == 'size':
                    desc[r[0]] = (r[4], r[5] if len(r) > 5 else '')
    p64 = ptr64_layout(sizes, by)
    # order: embedded structs before their users
    order, done = [], set()

    def visit(s, stack=()):
        if s in done or s in stack:
            return
        for r in by.get(s, []):
            b, p, d = type_parts(r[2])
            if not p and b in sizes:
                visit(b, stack + (s,))
        done.add(s)
        order.append(s)
    for s in sorted(sizes):
        visit(s)
    out = ['/* nfs4_types.h: generated by tools/merge_types.py from symbols/types/<group>.tsv. Do not edit.',
           '   The layout of spec R09b (D15/D16/D28): each struct keeps its i686 body with a 4-byte marker',
           '   _p32_<field> where each pointer was (its declaration is in the comment); the pointers of a type T live',
           '   in its block, 8 bytes each in the order of their offsets, at the distance D_T from the start: for a type',
           '   never embedded, the C members at the end; for an embedded one, past the end of every container, read by',
           '   PFIELD(). The macros are in src/include/ptr64.h; the constants at the end of this file. The plain i686',
           '   layout went with spec A07 (the i686 build: the tag i686-final). */',
           '#pragma once',
           '#pragma pack(push, 1)', '']
    out += [f'struct {s};' for s in sorted(sizes)] + ['']
    for s in order:
        conf, d = desc.get(s, ('', ''))
        i64 = p64.get(s)
        out.append(f'/* {cmt(d)} [{conf}] */')
        if i64:
            extra = f', x86-64 0x{i64["total"]:x} (block at 0x{i64["D"]:x})'
            if i64['embedded']:
                cont = sorted({c for c in p64 for b, _ in p64[c]['embeds'] if b == s})
                extra += ', embedded in ' + ', '.join(cont)
        else:
            extra = ''
        out.append(f'struct {s} {{  /* size 0x{sizes[s]:x}{extra} */')
        pos = 0
        for r in sorted(by.get(s, []), key=lambda r: int(r[1], 16)):
            off = int(r[1], 16)
            if off > pos:
                out.append(f'    unsigned char _pad_{pos:x}[0x{off - pos:x}];')
            decl = c_decl(r[2], r[3])
            if is_ptr_type(r[2]):
                dims = ''.join(f'[{x}]' for x in type_parts(r[2])[2])
                out.append(f'    unsigned int _p32_{r[3]}{dims};  /* 0x{off:x}: {decl} [{r[4]}] {cmt(r[5])} */')
            else:
                out.append(f'    {decl};  /* 0x{off:x} [{r[4]}] {cmt(r[5])} */')
            pos = off + type_size(r[2], sizes)
        if pos < sizes[s]:
            out.append(f'    unsigned char _pad_{pos:x}[0x{sizes[s] - pos:x}];')
        if i64 and not i64['embedded']:
            app = []
            at = sizes[s]
            if i64['nslots']:
                if i64['D'] > at:
                    app.append(f'    unsigned char _p64_pad[0x{i64["D"] - at:x}];')
                at = i64['D']
                for off, r, k in sorted(i64['own'], key=lambda x: x[2]):
                    if i64['D'] + 8 * k > at:
                        app.append(f'    unsigned char _p64_gap_{at:x}[0x{i64["D"] + 8 * k - at:x}];  /* slots of the '
                                   f'family */')
                    app.append(f'    {c_decl(r[2], r[3])};  /* 0x{i64["D"] + 8 * k:x}: the pointer of 0x{off:x} */')
                    at = i64['D'] + 8 * (k + slot_count(r[2]))
                if i64['D'] + 8 * i64['nslots'] > at:
                    app.append(f'    unsigned char _p64_gap_{at:x}[0x{i64["D"] + 8 * i64["nslots"] - at:x}];  /* slots of '
                               f'the family */')
                at = i64['D'] + 8 * i64['nslots']
            if i64['total'] > at:
                app.append(f'    unsigned char _p64_sub[0x{i64["total"] - at:x}];  /* the blocks of the '
                           f'embedded structs */')
            out += app
        out.append('};')
        out.append(f'typedef struct {s} {s};')
        if i64 and i64['embedded']:
            # a local of an embedded type (PVAR, ptr64.h): its block lies past the body, so on x86-64 the local has
            # the room of PSIZE; the same fields by an anonymous struct
            k0 = len(out) - 2
            while not out[k0].startswith(f'struct {s} {{'):
                k0 -= 1
            body = out[k0 + 1:len(out) - 2]
            out += [f'typedef union {s}_v {{', '    struct {']
            out += ['    ' + ln for ln in body]
            out += ['    };', f'    unsigned char _room[0x{i64["total"]:x}];', f'}} {s}_v;']
        out.append('')
    out.append('#pragma pack(pop)')
    out.append('')
    # the constants of src/include/ptr64.h: P64S_<T> (PSIZE), P64_<T>_<off> (PSLOT: every pointer slot of T in i686
    # offsets, those of its sub-objects too), P64F_<T>_<field>(p) (PFIELD)
    out.append('/* ptr64 (spec R09b): sizes (P64S_, and P32S_ of the i686 body), slots and pointer fields */')
    out.append('/* the place of a pointer: in the mirror if the object lies in the data block (copters, props,')
    out.append('   tables of the block), else at the distance of its type (src/data/nfs4_data_ptr.c, spec R09b D31) */')
    out.append('void *nfs4_pslot(void *p, unsigned int off, unsigned int x64);')
    for s in sorted(p64):
        i = p64[s]
        out.append(f'#define P64S_{s} 0x{i["total"]:x}')
        out.append(f'#define P32S_{s} 0x{sizes[s]:x}')
        pairs = ', '.join(f'0x{so:x}, 0x{i["slots"][so]:x}' for so in sorted(i['slots']))
        out.append(f'static const unsigned int P64O_{s}[] = {{{pairs}, 0xffffffff}};   /* PCOPY: i686, x86-64 */')
        for so in sorted(i['slots']):
            out.append(f'#define P64_{s}_0x{so:x} 0x{i["slots"][so]:x}')
        for off, r, k in i['own']:
            out.append(f'#define P64F_{s}_{r[3]}(p) (*({c_ptr_to(r[2])})nfs4_pslot((void *)(p), 0x{off:x}, '
                       f'0x{i["D"] + 8 * k:x}))')
    p = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_types.h')     # A12 (D11): with the other headers
    open(p, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    nemb = sum(1 for s in p64 if p64[s]['embedded'])
    print(f'header: {len(order)} structs ({len(p64)} with pointers, {nemb} embedded) -> {os.path.relpath(p, ROOT)}')
    for s in ('Car', 'TrackPos', 'MenuEntry', 'MenuEntryHeader', 'CarRecord', 'NetSock'):
        if s in p64:
            print(f'  {s}: i686 0x{sizes[s]:x}, x86-64 0x{p64[s]["total"]:x}, block at 0x{p64[s]["D"]:x}')
    # layout check: compile-time asserts of every struct size and field offset (C89 negative-array trick): the offsets
    # of the i686 for what is not a pointer and for the markers, and the blocks
    chk = ['/* nfs4_types_check.c: generated by tools/merge_types.py. Compiles only if the layout of',
           '   nfs4_types.h matches symbols/types/<group>.tsv and the layout of spec R09b. Do not edit. */',
           '#include <stddef.h>', '#include "nfs4_types.h"', '#define CHK(n, c) typedef char n[(c) ? 1 : -1]', '']
    n64 = 0
    for s in order:
        i = p64.get(s)
        size64 = sizes[s] if not i or i['embedded'] else i['total']
        chk.append(f'CHK(sz_{s}, sizeof({s}) == 0x{size64:x});')
        n64 += 1
        if i:
            chk.append(f'CHK(ps_{s}, P64S_{s} == 0x{i["total"]:x} && P64S_{s} >= sizeof({s}));')
            n64 += 1
        for r in sorted(by.get(s, []), key=lambda r: int(r[1], 16)):
            if is_ptr_type(r[2]):
                chk.append(f'CHK(of_{s}_{r[3]}, offsetof({s}, _p32_{r[3]}) == {r[1]});')
                n64 += 1
                if not i['embedded']:
                    chk.append(f'CHK(ap_{s}_{r[3]}, offsetof({s}, {r[3]}) == P64_{s}_{r[1]});')
                    n64 += 1
            else:
                chk.append(f'CHK(of_{s}_{r[3]}, offsetof({s}, {r[3]}) == {r[1]});')
                n64 += 1
    q = os.path.join(TYPES, 'nfs4_types_check.c')
    open(q, 'w', encoding='utf-8', newline='\n').write('\n'.join(chk) + '\n')
    print(f'layout check: {n64} asserts -> {os.path.relpath(q, ROOT)}')


def main():
    a = sys.argv[1:]
    if not a:
        print(__doc__)
        return 1
    if a[0] == 'check':
        return 1 if check(a[1:] or all_groups()) else 0
    if a[0] == 'merge':
        return merge(a[1:])
    if a[0] == 'header':
        header()
        return 0
    print(__doc__)
    return 1


if __name__ == '__main__':
    sys.exit(main())
