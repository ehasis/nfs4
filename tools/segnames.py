"""Segment slugs for the source file names (roadmap R01).

The source files are named after the link segment (segNNN.c; until R06 also .asm, until R07 the difftest's
src/test/segNNN.c). Since A12 they live in folders by area: the game (seg <= 182) in src/game/<area>/, the EA
libraries in src/lib/<area>/, the folder from the dir column. R01 adds a readable slug after the number:
seg003_copbeh.c. The number stays the key
(notes, diary, modules.tsv)
and keeps the link order.

symbols/segnames.tsv is the source of truth (seg, slug, origin, ...), edited by hand and applied to the files
by `apply`. Slug sources:
  ea       original EA file name, from the assert strings (modules.tsv "anchor" column)
  prefix   dominant prefix of the segment's function names (names.tsv), share >= 50%
  review   dominant prefix with share < 50%, or generic prefix: needs a human look
  manual   edited by hand (set it yourself when you change a slug)

Usage:
  python -I tools/segnames.py propose [--refresh]   add rows for segments with source files and no row yet;
                                                    --refresh also regenerates every row not marked 'manual'
  python -I tools/segnames.py path NNN [c|asm]      the source file of a segment (the existing one, with or
                                                    without slug; else the name a new file gets from the table)
  python -I tools/segnames.py check                 files whose name or folder differs from the table, files
                                                    without a row, rows without a valid dir
  python -I tools/segnames.py apply [--dry] [--only DIR]
                                                    rename and move the files to the names and folders of the table
                                                    (git), update the files column (always, also with nothing to
                                                    move); --only lib, game/net...: only the moves into that folder

Other tools import seg_file / seg_path / seg_number / seg_canon / game_sources from here (tools/asm_gen.py,
tools/datasyms.py, the checks of the build...); a file is never looked up by a fixed folder.
"""
import collections
import csv
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NOTES = os.path.join(ROOT, 'symbols')
OUT = os.path.join(NOTES, 'segnames.tsv')
COLS = ['seg', 'slug', 'origin', 'share', 'group', 'dir', 'anchor', 'prefixes', 'files', 'sample']

# A12: the folder of each segment (column dir), relative to src/: the game (seg <= 182) by area under game/, the EA
# libraries under lib/. A segment without dir goes to dir_default() (check warns).
DIRS = {'game/' + d for d in ('frontend', 'ai', 'race', 'render', 'hud', 'audio', 'net', 'input', 'db', 'core')} | \
       {'lib/' + d for d in ('plat', 'gfx', 'snd', 'net', 'video', 'math', 'rt')}
LAST_GAME_SEG = 182


def dir_default(seg):
    return 'game/core' if int(seg) <= LAST_GAME_SEG else 'lib/rt'

# kind -> extension; the files of a kind are looked up in every folder of TREES (A12)
KINDS = {'c': '.c', 'asm': '.asm'}
TREES = ('src/game', 'src/lib')
# A12 (D15): a check that finds no file must not pass: game_sources fails with fewer segments than this
MIN_SOURCES = 471
SEGFILE = re.compile(r'^seg(\d{3})(?:_([a-z0-9_]+))?\.(c|asm)$')


def seg_number(path):
    """Segment number of a source file name (segNNN.c, segNNN_slug.asm...), None for other files."""
    m = SEGFILE.match(os.path.basename(path))
    return int(m.group(1)) if m else None


def seg_canon(name):
    """File name without the slug (seg026_world.c -> seg026.c): the key the notes use. Other names unchanged."""
    m = SEGFILE.match(os.path.basename(name))
    return f'seg{m.group(1)}.{m.group(3)}' if m else os.path.basename(name)


def _walk():
    """(absolute path, match) of every segment file under TREES, sorted by file name (the link order)."""
    out = []
    for t in TREES:
        for d, _, files in os.walk(os.path.join(ROOT, t)):
            for f in files:
                m = SEGFILE.match(f)
                if m:
                    out.append((os.path.normpath(os.path.join(d, f)), m))
    return sorted(out, key=lambda x: (os.path.basename(x[0]), x[0]))


def seg_files(kind):
    """{segment: [absolute paths]} of the existing files of a kind."""
    ext = KINDS[kind]
    out = collections.defaultdict(list)
    for p, m in _walk():
        if '.' + m.group(3) == ext:
            out[int(m.group(1))].append(p)
    return out


def game_sources(minimum=MIN_SOURCES):
    """Absolute paths of every segment .c (game and libraries), sorted by file name (A12, D15). Fails with fewer
    than `minimum` files: a check that reads no file must not pass."""
    out = [p for p, m in _walk() if m.group(3) == 'c']
    if len(out) < minimum:
        raise SystemExit(f'segnames: only {len(out)} segment sources under {" and ".join(TREES)} '
                         f'(at least {minimum} expected)')
    return out


def seg_file(n, kind='c'):
    """The existing file of segment n (with or without slug), None if there is none."""
    hits = seg_files(kind).get(int(n), [])
    if len(hits) > 1:
        raise SystemExit(f'seg{int(n):03d}: more than one {kind} file: ' + ', '.join(map(os.path.basename, hits)))
    return hits[0] if hits else None


def slugs():
    """{segment: slug} from symbols/segnames.tsv."""
    return {int(r['seg']): r['slug'] for r in read_tsv(OUT)} if os.path.exists(OUT) else {}


def dirs():
    """{segment: folder relative to src/} from the dir column (empty when unset)."""
    return {int(r['seg']): r.get('dir') or '' for r in read_tsv(OUT)} if os.path.exists(OUT) else {}


def seg_new_file(n, kind='c', table=None, folders=None):
    """The path a file of segment n gets from the table (src/<dir>/segNNN_slug.ext); segNNN.ext in the default
    folder when it has no row yet (then `propose` adds the row and `apply` renames it)."""
    ext = KINDS[kind]
    slug = (slugs() if table is None else table).get(int(n))
    d = (dirs() if folders is None else folders).get(int(n)) or dir_default(n)
    return os.path.join(ROOT, 'src', *d.split('/'), f'seg{int(n):03d}_{slug}{ext}' if slug else f'seg{int(n):03d}{ext}')


def seg_path(n, kind='c'):
    """The existing file, else the name for a new one."""
    return seg_file(n, kind) or seg_new_file(n, kind)

# First tokens too generic to be a slug alone: use the first two tokens when they are dominant.
GENERIC = {'fe', 'ai', 'net', 'snd', 'sess', 'win', 'plat', 'gfx', 'audio', 'render', 'game', 'car', 'race',
           'menu', 'rt', 'lib', 'sys', 'util', 'misc', 'get', 'set', 'is', 'do', 'init'}
UNNAMED = re.compile(r'^(FUN|thunk_FUN|LAB|DAT)_')


def read_tsv(path):
    with open(path, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def source_files():
    """seg number -> list of existing source files (relative, '/'), .c and .asm, in src/game and src/lib."""
    files = collections.defaultdict(list)
    for p, m in _walk():
        files[int(m.group(1))].append(rel(p))
    return files


def write_table(rows):
    with open(OUT, 'w', encoding='utf-8', newline='') as f:
        w = csv.DictWriter(f, fieldnames=COLS, delimiter='\t', lineterminator='\n', extrasaction='ignore')
        w.writeheader()
        for r in rows:
            w.writerow(r)


def tokens(name):
    t = [x for x in name.lstrip('_').lower().split('_') if x]
    return t


HEXTOK = re.compile(r'^(0x)?[0-9a-f]{5,}$|^\d+$')


def longest_prefix(fl):
    """Dominant name prefix, in tokens: the top first token, extended by one more token (up to 3) while the
    extension still covers 80% of the functions (50% when the shorter prefix is generic). Returns
    (prefix, functions covered, still generic)."""
    toks = [t for t in (tokens(x) for x in fl) if t]
    n = len(fl)
    if n == 1:  # one function: its whole name (without an address suffix), up to 32 characters
        t = [x for x in toks[0] if not HEXTOK.match(x)]
        while len(t) > 1 and len('_'.join(t)) > 32:
            t.pop()
        return '_'.join(t), 1, False
    best = collections.Counter(t[0] for t in toks).most_common(1)[0]
    pref, k = [best[0]], best[1]
    while len(pref) < 3:
        generic = pref[-1] in GENERIC or (len(pref) == 1 and len(pref[0]) <= 2)
        c = collections.Counter(t[len(pref)] for t in toks
                                if len(t) > len(pref) and t[:len(pref)] == pref and not HEXTOK.match(t[len(pref)]))
        if not c:
            break
        tok, kk = c.most_common(1)[0]
        if kk < (0.5 if generic else 0.8) * n:
            break
        pref, k = pref + [tok], kk
    generic = len(pref) == 1 and (pref[0] in GENERIC or len(pref[0]) <= 2)
    return '_'.join(pref), k, generic


MAXLEN = 20
# Words dropped first when a slug is too long (never the first token).
FILLER = {'to', 'by', 'with', 'the', 'of', 'for', 'and', 'or', 'is', 'get', 'set', 'run', 'find', 'calc',
          'check', 'do', 'open', 'apply', 'make', 'process', 'load', 'stage', 'fn', 'table',
          'all', 'if', 'from', 'into'}
ABBR = {'stereo': 'st', 'mono': 'mn', 'convert': 'cvt', 'decode': 'dec', 'register': 'reg', 'surround': 'surr',
        'reciprocal': 'recip', 'command': 'cmd', 'display': 'disp', 'parse': 'parse', 'volume': 'vol',
        'unrolled': 'unr', 'encoded': 'enc', 'default': 'def', 'linked': 'link', 'final': 'final',
        'stream': 'strm', 'channel': 'chan', 'process': 'proc', 'params': 'par', 'param': 'par', 'master': 'mst', 'queue': 'q'}


def shorten(slug):
    """Shorten a slug longer than MAXLEN: drop filler words, then abbreviate, then drop tokens before the last."""
    t = slug.split('_')
    i = len(t) - 1
    while len('_'.join(t)) > MAXLEN and i >= 1:
        if t[i] in FILLER and len(t) > 2:
            del t[i]
        i -= 1
    for i in range(1, len(t)):
        if len('_'.join(t)) <= MAXLEN:
            break
        t[i] = ABBR.get(t[i], t[i])
    while len('_'.join(t)) > MAXLEN and len(t) > 2:
        del t[-2]  # keep the prefix and the last token (it usually tells the variants apart)
    return '_'.join(t)


def slugify(s):
    s = re.sub(r'[^a-z0-9]+', '_', s.lower()).strip('_')
    t = s.split('_')
    s = '_'.join(x for i, x in enumerate(t) if i == 0 or x != t[i - 1])  # camopt_camopt -> camopt
    return s or 'misc'


def propose(refresh=False):
    mods = {int(r['seg']): r for r in read_tsv(os.path.join(NOTES, 'modules.tsv'))}
    names = {r['address'].lower(): r['name'] for r in read_tsv(os.path.join(NOTES, 'names.tsv'))}
    group = {int(r['seg']): r['group'] for r in read_tsv(os.path.join(NOTES, 'lib-triage.tsv'))}
    funcs = collections.defaultdict(list)
    for r in read_tsv(os.path.join(NOTES, 'function-module.tsv')):
        n = names.get(r['address'].lower())
        if n and not UNNAMED.match(n):
            funcs[int(r['seg'])].append(n)

    # existing rows stay as they are (a slug must not change by itself when names.tsv changes); with --refresh
    # only the 'manual' ones
    keep = {}
    if os.path.exists(OUT):
        for r in read_tsv(OUT):
            if not refresh or r['origin'] == 'manual':
                keep[int(r['seg'])] = r

    files = source_files()
    rows = []
    for seg in sorted(set(files) | set(keep)):
        fl = funcs.get(seg, [])
        n = len(fl)
        c1 = collections.Counter(tokens(x)[0] for x in fl if tokens(x))
        alts = ', '.join(f'{k} {v}' for k, v in c1.most_common(4))
        anchor = mods.get(seg, {}).get('anchor', '')
        if seg in keep:
            r = keep[seg]
            r['files'] = ' '.join(files.get(seg, []))
            rows.append(r)
            continue
        if anchor:
            slug, origin = slugify(os.path.splitext(anchor.replace('\\', '/').split('/')[-1])[0]), 'ea'
            share = f'{c1.most_common(1)[0][1] if c1 else 0}/{n}'
        elif c1:
            slug, k, generic = longest_prefix(fl)
            origin = 'prefix' if k * 2 >= n and not generic else 'review'
            share = f'{k}/{n}'
            slug = shorten(slugify(slug))
        else:
            slug, origin, share = 'misc', 'review', f'0/{n}'
        sample = ', '.join(fl[:6])
        rows.append({'seg': f'{seg:03d}', 'slug': slug, 'origin': origin, 'share': share,
                     'group': 'game' if seg <= 181 else group.get(seg, ''), 'dir': '', 'anchor': anchor,
                     'prefixes': alts, 'files': ' '.join(files[seg]), 'sample': sample})

    write_table(rows)
    cnt = collections.Counter(r['origin'] for r in rows)
    dup = collections.Counter(r['slug'] for r in rows)
    print(f'{len(rows)} segments -> {os.path.relpath(OUT, ROOT)}: ' + ', '.join(f'{k} {v}' for k, v in cnt.items()))
    print('repeated slugs:', ', '.join(f'{k} x{v}' for k, v in dup.most_common() if v > 1) or 'none')


SLUG_OK = re.compile(r'^[a-z0-9]+(?:_[a-z0-9]+)*$')


def plan():
    """(renames [(old, new) absolute], problems [text]) to bring the files to the names of the table."""
    table, folders = slugs(), dirs()
    renames, problems = [], []
    if os.path.exists(OUT):
        for r in read_tsv(OUT):
            d = r.get('dir') or ''
            if not d:
                problems.append(f'seg{r["seg"]}: no dir (goes to {dir_default(r["seg"])}; set the dir column)')
            elif d not in DIRS:
                problems.append(f'seg{r["seg"]}: bad dir {d!r} (one of: {", ".join(sorted(DIRS))})')
    for seg, slug in sorted(table.items()):
        if not SLUG_OK.match(slug):
            problems.append(f'seg{seg:03d}: bad slug {slug!r} (lower case letters, digits, single _)')
    for kind in KINDS:
        for seg, paths in sorted(seg_files(kind).items()):
            if len(paths) > 1:
                problems.append(f'seg{seg:03d}: more than one {kind} file: ' + ', '.join(map(os.path.basename, paths)))
                continue
            if seg not in table:
                problems.append(f'seg{seg:03d}: {os.path.relpath(paths[0], ROOT)} has no row in the table '
                                '(python -I tools/segnames.py propose)')
                continue
            new = seg_new_file(seg, kind, table, folders)
            if os.path.normcase(os.path.normpath(paths[0])) != os.path.normcase(os.path.normpath(new)):
                if os.path.exists(new):
                    problems.append(f'seg{seg:03d}: {os.path.relpath(new, ROOT)} already exists')
                else:
                    renames.append((paths[0], new))
    return renames, problems


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def check():
    renames, problems = plan()
    for p in problems:
        print('PROBLEM ' + p)
    for o, n in renames:
        print(f'rename  {rel(o)} -> {rel(n)}')
    print(f'check: {len(renames)} files to rename or move, {len(problems)} problems')
    return not renames and not problems


def git(*args):
    subprocess.run(['git', *args], cwd=ROOT, check=True)


def apply(dry=False, only=None):
    """Bring the files to the table; `only` (a dir prefix: lib, game/net...) limits the moves to those folders."""
    renames, problems = plan()
    for p in problems:
        print('PROBLEM ' + p)
    if problems:
        print('apply: nothing renamed, fix the problems first')
        return False
    if only:
        base = os.path.join(ROOT, 'src', *only.strip('/').split('/'))
        renames = [(o, n) for o, n in renames if os.path.normcase(n).startswith(os.path.normcase(base) + os.sep)]
    tracked = set(subprocess.run(['git', 'ls-files', '--', *TREES], cwd=ROOT, check=True,
                                 capture_output=True, text=True).stdout.split())
    for o, n in renames:
        print(f'{"would rename" if dry else "rename"}  {rel(o)} -> {rel(n)}')
    if dry:
        print(f'apply: {len(renames)} files to rename or move')
        return True
    # git mv for tracked files: only the rename goes to the index, uncommitted edits of the file stay unstaged
    for o, n in renames:
        os.makedirs(os.path.dirname(n), exist_ok=True)
        if rel(o) in tracked:
            git('mv', '--', rel(o), rel(n))
        else:
            os.rename(o, n)
    for t in TREES:     # folders a move left empty
        for d, _, _ in os.walk(os.path.join(ROOT, t), topdown=False):
            if d != os.path.join(ROOT, t) and not os.listdir(d):
                os.rmdir(d)
    # the files column follows the files, also when nothing is renamed (a file added or removed, review R06)
    files = source_files()
    rows = read_tsv(OUT)
    for r in rows:
        r['files'] = ' '.join(files.get(int(r['seg']), []))
    write_table(rows)
    print(f'apply: {len(renames)} files renamed or moved')
    return True


def main():
    a = sys.argv[1:]
    if not a or a[0] not in ('propose', 'path', 'check', 'apply'):
        print(__doc__)
        return 1
    if a[0] == 'propose':
        propose(refresh='--refresh' in a[1:])
    elif a[0] == 'path':
        if len(a) < 2 or (len(a) > 2 and a[2] not in KINDS):
            print(__doc__)
            return 1
        print(rel(seg_path(int(a[1]), a[2] if len(a) > 2 else 'c')))
    elif a[0] == 'check':
        return 0 if check() else 1
    elif a[0] == 'apply':
        only = None
        if '--only' in a[1:]:
            k = a.index('--only')
            if k + 1 >= len(a) or a[k + 1].startswith('-'):
                print('apply: --only needs a folder (lib, game, game/net...)')
                return 1
            only = a[k + 1]
            if not any(d == only.strip('/') or d.startswith(only.strip('/') + '/') for d in DIRS):
                print(f'apply: --only {only}: no folder of the table is under it')
                return 1
        return 0 if apply(dry='--dry' in a[1:], only=only) else 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
