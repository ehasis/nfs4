"""Stage 3d-2: named symbols for the data of nfs4.exe.

usage: python -I tools/datasyms.py header            src/include/data/nfs4_data.h from the table
       python -I tools/datasyms.py convert <file.c ...>   DATA(type, 0xaddr) -> names, in place
       python -I tools/datasyms.py left [file.c ...]      what is still written as an address
       python -I tools/datasyms.py rename            after all batches: DAT_ names -> the local names convert found

convert also expands the local accessor macros (GF(a) DATA(float, a)), turns indexed accesses into
(*(T *)((char *)&name + i * k)) and the numbers of the data range left in the code into ADDR(name) (the same number:
tables of addresses, helpers that call NFS4_VA themselves; numbers that are not addresses are listed in
symbols/static/notaddr.tsv). nfs4_data.h is included by nfs4.h.

The table symbols/static/datasyms.tsv (address, name, type, origin, uses, aliases) is the source of truth of
these names, like symbols/names.tsv for functions; `init` made it once from the code, by rule, and since then
it is edited by hand (then `header` again). `init` went in spec R08a T04 with the NFS4_SCAN preprocessing it used
(tools/static_rawaddr.py): it is in the git history.

init (until spec R08a): every data address the C code reaches with a constant (or as the constant base of an indexed access,
marks() below, from the retired tools/static3d2_survey.py) and every `equ` of the .asm files gets one name:
  1. the name of symbols/globals.*.tsv;
  2. else the most used local name (`#define NAME DATA(type, 0xaddr)` in the C files, or an `equ` of a .asm),
     not a DAT_xxxxxxxx; ALL_CAPS names become g_<lower>;
  3. else DAT_00xxxxxx.
  A name is only taken if it is a free identifier: it appears nowhere in src/ (code, not comments or strings)
  except as that same local define (the header makes it a macro, visible everywhere). Type: the one
  the address is read with most often among the types the header knows (C types, nfs4_types.h, nfs4_globals.h);
  else `char`. The typed globals of nfs4_globals.h keep their name and type (name_t) and are declared there.

header: src/include/data/nfs4_data.h, included by each converted file (by nfs4.h once all are): one macro per name,
`#define name DATA(type, 0xaddr)`, in every build, so the generated code does not change (a real variable per
name would let the compiler assume that names do not overlap, and many are fields inside other data: stage 3d-3).

convert: in the given files, DATA(T, <constant>) -> name, or (*(T *)&name) when T is not the type of the name;
&DATA(T, c) -> &name or ((T *)&name); NFS4_VA(<constant>) -> ((unsigned long)&name). Then each local
`#define X <one of those>` is removed and X replaced by its body in the rest of the file (what the preprocessor did),
outside comments and strings, and #include "nfs4_data.h" is added after nfs4.h. Check: the exe stays byte for byte
identical (until spec R07 also the code of nfs4re.dll).
"""
import bisect
import collections
import csv
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from segnames import seg_canon, game_sources  # noqa: E402  (seg_canon: file names without the slug, the key of
                                                #              notaddr.tsv and the notes; A12: the segment sources)

TABLE = os.path.join(ROOT, 'symbols', 'static', 'datasyms.tsv')
HEADER = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_data.h')
LO, HI = 0x58f000, 0xa1e400
NUM = r'(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*'
CONST = re.compile(r'^[\s()]*(?:' + NUM + r')(?:[\s()]*[-+*][\s()]*(?:' + NUM + r'))*[\s()]*$')
BASE = re.compile(r'^[\s(]*(' + NUM + r')[\s)]*\+|\+\s*\(?\s*(' + NUM + r')[\s)]*$')   # base of an indexed access
MARK = '__nfs4va('
DEREF = re.compile(r'\(\s*\*\s*\(\s*([^()]+?)\s*\*\s*\)\s*$')
CAST = re.compile(r'\(\s*([^()]+?)\s*\)\s*$')
DEFINE = re.compile(r'^\s*#\s*define\s+(\w+)\s+\(?\s*(&?)\s*DATA\s*\(\s*([^,]+?)\s*,\s*(0[xX][0-9a-fA-F]+)\s*\)\s*\)?'
                    r'\s*(?:/[*/].*)?$')
BASIC = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'signed', 'unsigned', 'const', 'volatile',
         'struct', 'union', '__int64'}
# besides the segment sources (game_sources, A12)
SRCDIRS = ('src/runtime', 'src/headless', 'src/include', 'src/include/platform', 'src/include/data')


def cval(s):
    s = re.sub(r'([0-9a-fA-F])[uUlL]+\b', r'\1', s)
    return int(eval(s, {'__builtins__': {}}))     # only numbers and + - * ( ) (CONST matched)


def ntype(t):
    t = re.sub(r'\s+', ' ', t.strip())
    return re.sub(r'\s*\*\s*', ' *', t).replace(' *', '*').replace('*', ' *').strip()


def strip_code(text):
    """comments and string/char literals blanked (same length, newlines kept)"""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', text[i:j]))
            i = j
        elif text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i))
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            j = min(j + 1, n)
            out.append(' ' * (j - i))
            i = j
        else:
            out.append(c)
            i += 1
    return ''.join(out)


def src_files():
    out = list(game_sources())
    for d in SRCDIRS:
        out += glob.glob(os.path.join(ROOT, d, '*.c')) + glob.glob(os.path.join(ROOT, d, '*.h'))
    return sorted(f for f in out if os.path.normcase(f) != os.path.normcase(HEADER))    # not our own output


def known_types():
    names = set()
    for f in (os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_types.h'),
              os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_globals.h')):
        t = open(f, encoding='latin-1').read()
        names |= set(re.findall(r'^typedef\b[^;]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*;', t, re.M))
        names |= set(re.findall(r'^\}\s*(\w+)\s*;', t, re.M))
    return names


def resolvable(t, known):
    if '(' in t or '[' in t:
        return False
    words = re.findall(r'\w+', t)
    if not words:
        return False
    if words[0] in ('struct', 'union'):
        return len(words) == 2 or all(w in BASIC for w in words[2:])
    return all(w in BASIC or w in known for w in words)


def globals_tsv():
    out = {}
    for f in ('globals.dynimports.tsv', 'globals.agents.tsv'):
        with open(os.path.join(ROOT, 'symbols', f), encoding='utf-8') as fh:
            for row in csv.DictReader(fh, delimiter='\t'):
                out.setdefault(int(row['address'], 16), row['name'])
    return out


def globals_h():
    """typed globals declared by nfs4_globals.h: address -> name"""
    out = {}
    t = open(os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_globals.h'), encoding='latin-1').read()
    for m in re.finditer(r'NFS4_VA\((0x[0-9a-fA-F]+)\)', t):
        pre = t[:m.start()]
        nm = re.findall(r'#define (\w+) \(', pre)[-1]
        out[int(m.group(1), 16)] = nm
    for m in re.finditer(r'#define (\w+) \(\*\((\w+) \*\)NFS4_VA\((0x[0-9a-fA-F]+)\)\)', t):
        out[int(m.group(3), 16)] = m.group(1)
    return out


# ------------------------------------------------------------------ init

def load():
    rows = {}
    with open(TABLE, encoding='utf-8') as fh:
        for r in csv.DictReader(fh, delimiter='\t'):
            r.setdefault('note', '')
            r['note'] = r['note'] or ''
            rows[int(r['address'], 16)] = r
    return rows


def save(rows):
    """note: the comments of the local #defines that convert removed ("file: text", joined by " | ")"""
    with open(TABLE, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\t'.join(COLS) + '\n')
        for a in sorted(rows):
            fh.write('\t'.join(rows[a].get(c, '') or '' for c in COLS) + '\n')


def header():
    rows = load()
    L = ['/* nfs4_data.h: generated by tools/datasyms.py header from symbols/static/datasyms.tsv. Do not edit.',
         '   Named data of nfs4.exe (stage 3d-2): the C code uses these names, and the addresses are only here.',
         '   The names are the fields of the data block src/data/nfs4_data.c (nfs4_data_fields.h; until spec R07 they',
         '   also read the game\'s variable in nfs4re.dll and the difftest, through DATA). They stay macros on',
         '   purpose: many names are fields or elements inside other named data, and as separate variables the',
         '   compiler could assume they do not overlap; real variables, with the bounds of each object, are stage',
         '   3d-3. The typed globals of symbols/globals.*.tsv are in nfs4_globals.h. */',
         '#ifndef NFS4_DATA_H', '#define NFS4_DATA_H', '#include "re.h"', '#include "nfs4_types.h"',
         '#include "nfs4_globals.h"', '',
         '/* ADDR(name): the original address of a name, as a number (an integer constant expression), for the',
         '   tables of addresses. name__addr is that number. */',
         '#define ADDR(name)  name##__addr', '']
    mine = [(a, r) for a, r in sorted(rows.items()) if r['origin'] != 'globals_h']
    for a, r in mine:
        note = r['note'].replace('*/', '* /')
        L.append(f'#define {r["name"]}__addr {a:#x}')
        L.append(f'#define {r["name"]} DATA({r["type"]}, {r["name"]}__addr)' + (f'    /* {note} */' if note else ''))
    L += ['', '/* the typed globals of nfs4_globals.h */']
    for a, r in sorted(rows.items()):
        if r['origin'] == 'globals_h':
            L.append(f'#define {r["name"]}__addr {a:#x}')
    L += ['', '/* stage 3d-3b: the names are the fields of the data block (src/data/nfs4_data.c) */',
          '#include "nfs4_data_fields.h"',
          '', '#endif', '']
    open(HEADER, 'w', encoding='utf-8', newline='\n').write('\n'.join(L))
    print(f'datasyms: {len(mine)} names -> {os.path.relpath(HEADER, ROOT)}')


# ------------------------------------------------------------------ convert

def call_at(text, i):
    """text[i] starts NAME( ...: (end, [args at top level])"""
    j = text.index('(', i) + 1
    depth, start, args = 1, j, []
    while depth:
        c = text[j]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        if (c == ',' and depth == 1) or depth == 0:
            args.append(text[start:j])
            start = j + 1
        j += 1
    return j, args


def terms(a):
    """top-level + and - terms of an address expression: [(sign, text)] (None if a unary operator is in the way)"""
    out, depth, start, sign = [], 0, 0, '+'
    i = 0
    while i < len(a):
        c = a[i]
        if c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        elif c in '+-' and depth == 0 and a[i:i + 2] not in ('->', '++', '--') and a[i - 1:i + 1] not in ('++', '--'):
            t = a[start:i].strip()
            if not t:
                return None
            out.append((sign, t))
            sign, start = c, i + 1
        i += 1
    t = a[start:].strip()
    if not t:
        return None
    out.append((sign, t))
    return out


def split_base(a):
    """address expression with one constant data address as a top-level + term: (base, rest expression) or None"""
    ts = terms(a)
    if not ts or len(ts) < 2:
        return None
    hits = [k for k, (s, t) in enumerate(ts) if s == '+' and CONST.match(t) and LO <= cval(t) < HI]
    if len(hits) != 1:
        return None
    k = hits[0]
    rest = [x for j, x in enumerate(ts) if j != k]
    # a chain of + and - only: no top-level operator that binds less than + (a << 2 + b is a << (2 + b))
    for _, t in ts:
        depth = 0
        for j, c in enumerate(t):
            depth += c in '(['
            depth -= c in ')]'
            if depth == 0 and (c in '<>&|^?=,' and not (c == '&' and j == 0)):
                return None
    txt = ' '.join(f'{s} {t}' for s, t in rest)
    txt = txt[2:] if txt.startswith('+ ') else txt
    return cval(ts[k][1]), txt


def name_at(v, rows, keys):
    """name of address v, or the nearest name before it and the offset"""
    if v in rows:
        return rows[v]['name'], 0
    k = bisect.bisect_right(keys, v) - 1
    if k < 0:
        return None, 0
    return rows[keys[k]]['name'], v - keys[k]


def convert_text(text, rows):
    code = strip_code(text)
    keys = sorted(rows)
    out, pos, n = [], 0, collections.Counter()
    for m in re.finditer(r'((?<!&)&\s*)?\b(DATA|NFS4_VA)\s*\(', code):     # not the second & of &&
        if m.start() < pos:
            continue
        end, args = call_at(code, m.start(2))
        if m.group(2) == 'DATA':
            if len(args) < 2:
                continue
            ty, a = ','.join(args[:-1]).strip(), args[-1].strip()
        else:
            ty, a = None, args[0].strip()
        if not CONST.match(a):
            # indexed: DATA(T, 0xbase + expr) -> (*(T *)((char *)&name + (expr))), the base by its name
            sb = split_base(a)
            if not sb:
                continue
            v, rest = sb
            name, off = name_at(v, rows, keys)
            if not name:
                continue
            # the index expression (from the code text: a comment inside it is lost), converted too (nested DATA)
            src_args = call_at(text, m.start(2))[1]
            rest_src, _ = convert_text(re.sub(r'\s+', ' ', rest), rows)
            # no parentheses around the index: (char *)&name + a + b is ((base + a) + b), as in the original
            rest_src = rest_src.strip()
            idx = f'{off:#x} + {rest_src}' if off else rest_src
            idx = (idx if idx.startswith("-") else "+ " + idx)
            postfix = re.match(r'\s*(->|\[|\.(?!\d)|\()', code[end:end + 8])
            if m.group(2) == 'NFS4_VA':
                rep = f'((unsigned long)&{name} {idx})'
                s = m.start(2)
            else:
                ty_src = ','.join(src_args[:-1]).strip()
                if m.group(1) and not postfix:
                    rep = f'(({ty_src} *)((char *)&{name} {idx}))'
                    s = m.start()
                else:
                    rep = f'(*({ty_src} *)((char *)&{name} {idx}))'
                    s = m.start(2)
            out.append(text[pos:s])
            out.append(rep)
            pos = end
            n['indexed'] += 1
            continue
        v = cval(a)
        r = rows.get(v)
        if not r:
            name, off = name_at(v, rows, keys)
            if not name or off > 0x1000:
                continue
            # an address inside a named object: name + offset
            postfix = re.match(r'\s*(->|\[|\.(?!\d)|\()', code[end:end + 8])
            if m.group(2) == 'NFS4_VA':
                rep, s = f'((unsigned long)&{name} + {off:#x})', m.start(2)
            else:
                ty_src = ','.join(call_at(text, m.start(2))[1][:-1]).strip()
                if m.group(1) and not postfix:
                    rep, s = f'(({ty_src} *)((char *)&{name} + {off:#x}))', m.start()
                else:
                    rep, s = f'(*({ty_src} *)((char *)&{name} + {off:#x}))', m.start(2)
            out.append(text[pos:s])
            out.append(rep)
            pos = end
            n['inside'] += 1
            continue
        name, st = r['name'], ntype(r['type'])
        ty_src = text[m.start(2):end]
        ty_src = ','.join(call_at(text, m.start(2))[1][:-1]).strip() if ty is not None else None
        # &DATA(...)->x, &DATA(...)[i]: the & takes the postfix expression, not DATA: leave it in the text
        postfix = re.match(r'\s*(->|\[|\.(?!\d)|\()', code[end:end + 8])
        if m.group(2) == 'NFS4_VA':
            rep = f'((unsigned long)&{name})'
            s = m.start(2)
        elif m.group(1) and not postfix:
            rep = f'&{name}' if ntype(ty) == st else f'(({ty_src} *)&{name})'
            s = m.start()
        else:
            rep = name if ntype(ty) == st else f'(*({ty_src} *)&{name})'
            s = m.start(2)
        out.append(text[pos:s])
        out.append(rep)
        pos = end
        n[m.group(2)] += 1
    out.append(text[pos:])
    return ''.join(out), n


LOCALDEF = re.compile(r'^\s*#\s*define\s+(\w+)\s+(\(?\s*&?\s*DATA\s*\(\s*[^()]+?\s*,\s*(0[xX][0-9a-fA-F]+)\s*\)\s*\)?)'
                      r'\s*(/\*.*\*/|//.*)?\s*$')


def inline_defines(text, rows, notes=None, where=''):
    """Before convert_text: each local `#define X DATA(T, 0xaddr)` (or &DATA, in parentheses) of a named address is
    removed and X replaced by its body after it, outside comments and strings: what the preprocessor did. Then
    convert_text turns the bodies into names, and a local X that is also a name of the table (with another type or
    meaning) cannot be confused with the name. The comment of the define goes to notes[address] ("where: X: text")."""
    lines = text.split('\n')
    n = 0
    i = 0
    while i < len(lines):
        m = LOCALDEF.match(lines[i])
        if not m or int(m.group(3), 16) not in rows:
            i += 1
            continue
        x, body = m.group(1), m.group(2).strip()
        rest = '\n'.join(lines[i + 1:])
        code = strip_code(rest)
        if re.search(r'#\s*(if|ifdef|ifndef|elif|undef)\b[^\n]*\b' + x + r'\b', code) \
                or re.search(r'#\s*' + x + r'\b|##\s*' + x + r'\b|\b' + x + r'\s*##', code):
            i += 1
            continue
        rep = body if body.startswith('(') or body.startswith('DATA') else f'({body})'
        # the define lasts until the next #define or #undef of the same name (seg016 defines one twice)
        stop = re.search(r'^[ \t]*#[ \t]*(?:define|undef)[ \t]+' + re.escape(x) + r'\b', code, re.M)
        limit = stop.start() if stop else len(code)
        out, pos = [], 0
        for mm in re.finditer(r'\b' + re.escape(x) + r'\b', code[:limit]):
            out.append(rest[pos:mm.start()])
            out.append(rep)
            pos = mm.end()
        out.append(rest[pos:])
        lines = lines[:i] + ''.join(out).split('\n')
        n += 1
        a = int(m.group(3), 16)
        if rows[a]['name'].startswith('DAT_') and not re.fullmatch(r'DAT_[0-9a-fA-F]{8}', x):
            SUGGEST[a][x] += 1
        if notes is not None and m.group(4):
            c = re.sub(r'^/\*\s*|\s*\*/$|^//\s*', '', m.group(4)).strip()
            if c:
                notes[int(m.group(3), 16)].append(f'{where}: {x}: {c}')
    return '\n'.join(lines), n


NOTADDR = os.path.join(ROOT, 'symbols', 'static', 'notaddr.tsv')


def not_addresses():
    """symbols/static/notaddr.tsv: numbers of the data range that are not addresses (file, number or *, reason)"""
    out = collections.defaultdict(set)
    with open(NOTADDR, encoding='utf-8') as fh:
        for r in csv.DictReader(fh, delimiter='\t'):
            out[r['file']].add(r['number'] if r['number'] == '*' else int(r['number'], 16))
    return out


def addr_literals(text, rows, fname, skip):
    """the numbers of the data range left in the code (tables of addresses, addresses given to helpers that call
    NFS4_VA, #define NAME 0xaddr) -> ADDR(name), the same number (nfs4_data.h). An address without a name gets a
    new row DAT_00xxxxxx (origin 'addr'). Numbers listed in notaddr.tsv are not addresses."""
    if '*' in skip:
        return text, 0
    code = strip_code(text)
    out, pos, n = [], 0, 0
    for m in re.finditer(r'(?<![\w.])0[xX]([0-9a-fA-F]+)[uUlL]*(?![\w.])', code):
        v = int(m.group(1), 16)
        if not (LO <= v < HI) or v in skip:
            continue
        if v not in rows:
            nm = f'DAT_{v:08x}'
            rows[v] = dict(address=f'{v:#x}', name=nm, type='char', origin='addr', uses='0', aliases='',
                           note=f'{fname}: address used as a number')
        out.append(text[pos:m.start()])
        out.append(f'ADDR({rows[v]["name"]})')
        pos = m.end()
        n += 1
    out.append(text[pos:])
    return ''.join(out), n


SUGGEST = collections.defaultdict(collections.Counter)      # address -> local names of a DAT_ name (inline_defines)
PENDING = os.path.join(ROOT, 'build', 'datasyms-batch', 'rename.tsv')


def rename_pending():
    """the local names found by convert for DAT_ names (build/datasyms-batch/rename.tsv): each DAT_xxxxxxxx becomes the
    most used local name (ALL_CAPS -> g_lower) if it is a free identifier, in all of src/, the table and the header.
    Names are macros, so the code does not change."""
    if not os.path.exists(PENDING):
        print('datasyms rename: nothing pending')
        return
    rows = load()
    sug = collections.defaultdict(collections.Counter)
    for ln in open(PENDING, encoding='utf-8'):
        a, x, k = ln.rstrip('\n').split('\t')
        sug[int(a, 16)][x] += int(k)
    files = src_files()
    texts = {f: open(f, encoding='latin-1').read() for f in files}
    occ = collections.Counter()
    for f, t in texts.items():
        for w in set(re.findall(r'\b[A-Za-z_]\w*\b', strip_code(t))):
            occ[w] += 1
    taken = {r['name'] for r in rows.values()} | known_types()
    ren = {}
    for a, c in sorted(sug.items()):
        if not rows[a]['name'].startswith('DAT_'):
            continue
        for x, _ in sorted(c.items(), key=lambda kv: (-kv[1], kv[0])):
            nm = x
            if re.fullmatch(r'[A-Z0-9_]+', x):
                nm = x.lower() if x.lower().startswith('g_') else 'g_' + x.lower()
            if nm in taken or occ[nm] or nm in ren.values():
                continue
            ren[rows[a]['name']] = nm
            rows[a]['aliases'] = ','.join(sorted((set(filter(None, rows[a]['aliases'].split(','))) | set(c)) - {nm}))
            rows[a]['name'] = nm
            break
    if ren:
        pat = re.compile(r'\b(' + '|'.join(map(re.escape, ren)) + r')\b')
        for f, t in texts.items():
            new = pat.sub(lambda m: ren[m.group(1)], t)
            if new != t:
                open(f, 'w', encoding='latin-1', newline='\n').write(new)
        save(rows)
        header()
    os.remove(PENDING)
    print(f'datasyms rename: {len(ren)} DAT_ names renamed, {len(sug) - len(ren)} left (not free)')


FNDEF = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)\(([\w\s,]*)\)[ \t]*(.*?)[ \t]*$')


def accessor(body):
    """a macro body that reaches data through DATA/NFS4_VA with an address made from its parameters only (no
    constant data address in it): GF(a) DATA(float, a), STR(a) (&DATA(char, a)), EHI(a) DATA(short, (a) + 2)"""
    found = False
    for m in re.finditer(r'\b(DATA|NFS4_VA)\s*\(', body):
        try:
            _, args = call_at(body, m.start())
        except (ValueError, IndexError):
            return False
        a = args[-1]
        if any(LO <= int(x, 16) < HI for x in re.findall(r'0[xX]([0-9a-fA-F]+)', a)):
            return False
        found = True
    return found


def expand_macros(text, report=None):
    """Each local one-line function-like macro that is an accessor (see accessor()) is removed and its uses after it
    are replaced by the body with the arguments put in (what the preprocessor did), outside comments and strings;
    then the DATA(T, 0xaddr) of each use turns into a name. Repeated until none is left (an accessor made of
    another). Its comment, if any, goes to report."""
    n = 0
    while True:
        code = strip_code(text)
        hit = None
        for m in re.finditer(r'^[^\n]*$', code, re.M):
            d = FNDEF.match(m.group(0))
            if not d or code[m.end() - 1:m.end()] == '\\':
                continue
            x, params, body = d.group(1), [p.strip() for p in d.group(2).split(',')], d.group(3)
            if '#' in body or '"' in body or "'" in body or not accessor(body):
                continue
            hit = (m.start(), m.end(), x, params, body)
            break
        if not hit:
            return text, n
        s, e, x, params, body = hit
        if report is not None:
            cm = re.search(r'/\*(.*?)\*/|//(.*)$', text[s:e])
            report.append(f'{x}({", ".join(params)}) {body}' + (f'   /* {cm.group(1) or cm.group(2)} */'.replace(
                '/* /*', '/*') if cm else ''))
        # the define lasts until the next #define or #undef of the same name
        stop = re.search(r'^[ \t]*#[ \t]*(?:define|undef)[ \t]+' + re.escape(x) + r'\b', code[e:], re.M)
        limit = e + (stop.start() if stop else len(code) - e)
        bcode = strip_code(body).strip()

        def expand(seg, segcode):
            out, pos = [], 0
            for mm in re.finditer(r'\b' + re.escape(x) + r'\s*\(', segcode):
                if mm.start() < pos:
                    continue
                end, args = call_at(segcode, mm.start())
                if len(args) != len(params) and not (params == [''] and args == ['']):
                    raise SystemExit(f'{x}: {len(args)} arguments for {len(params)} parameters')
                sargs = call_at(seg, mm.start())[1]
                # each argument expanded first (nested uses of the same macro)
                sub = {p: expand(sa, ca).strip() for p, sa, ca in zip(params, sargs, args)}
                out.append(seg[pos:mm.start()])
                out.append(re.sub(r'\b\w+\b', lambda w: sub.get(w.group(0), w.group(0)), bcode))
                pos = end
            out.append(seg[pos:])
            return ''.join(out)
        pos = e + 1 if text[e:e + 1] == '\n' else e
        text = text[:s] + expand(text[pos:limit], code[pos:limit]) + text[limit:]
        n += 1


def convert(files):
    rows = load()
    tot = collections.Counter()
    notes = collections.defaultdict(list)
    notaddr, added = not_addresses(), 0
    for f in files:
        text = open(f, encoding='latin-1').read()
        rep = []
        text0 = text
        text, nm = expand_macros(text, rep)
        for r in rep:
            print(f'  {os.path.basename(f)}: expanded {r}')
        key = seg_canon(f)  # seg026_world.c -> seg026.c
        new, nd = inline_defines(text, rows, notes, os.path.splitext(key)[0])
        text = text0
        new, n = convert_text(new, rows)
        before = len(rows)
        new, n['ADDR'] = addr_literals(new, rows, os.path.splitext(key)[0], notaddr.get(key, set()))
        added += len(rows) - before
        n['defines'] += nd
        n['macros'] += nm
        if new != text and '#include "nfs4_data.h"' not in new:
            m = re.search(r'^#include "nfs4\.h"[^\n]*\n', new, re.M)
            if not m:
                raise SystemExit(f'{f}: no #include "nfs4.h" line')
            new = new[:m.end()] + '#include "nfs4_data.h"   /* named data (stage 3d-2, tools/datasyms.py) */\n' \
                + new[m.end():]
        if new != text:
            open(f, 'w', encoding='latin-1', newline='\n').write(new)
        tot += n
        print(f'{os.path.basename(f)}: DATA {n["DATA"]}, NFS4_VA {n["NFS4_VA"]}, indexed {n["indexed"]}, '
              f'inside {n["inside"]}, local defines {nd}, accessor macros {nm}')
    if SUGGEST:
        os.makedirs(os.path.dirname(PENDING), exist_ok=True)
        with open(PENDING, 'a', encoding='utf-8', newline='\n') as fh:
            for a, c in sorted(SUGGEST.items()):
                for x, k in c.items():
                    fh.write(f'{a:#x}\t{x}\t{k}\n')
    # the comments of the removed defines: kept in the table (and so in the header)
    if (notes or added) and '--no-notes' not in sys.argv:
        for a, ns in notes.items():
            old = [x for x in rows[a]['note'].split(' | ') if x]
            rows[a]['note'] = ' | '.join(old + [x.replace('\t', ' ') for x in ns if x not in old])
        save(rows)
        header()
    print(f'datasyms convert: {len(files)} files, {dict(tot)}, {sum(map(len, notes.values()))} comments kept in '
          f'{os.path.relpath(TABLE, ROOT)}')


def left(files):
    files = files or game_sources()
    tot = 0
    for f in files:
        code = strip_code(open(f, encoding='latin-1').read())
        k = len(re.findall(r'\b(?:DATA|NFS4_VA)\s*\(', code))
        tot += k
        if k and len(files) < 50:
            print(f'{os.path.basename(f)}: {k}')
    print(f'datasyms left: {tot} DATA/NFS4_VA in {len(files)} files')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['header']:
        header()
    elif a[:1] == ['convert']:
        convert([x for x in a[1:] if not x.startswith('--')])
    elif a[:1] == ['rename']:
        rename_pending()
    elif a[:1] == ['left']:
        left(a[1:])
    else:
        raise SystemExit(__doc__)
