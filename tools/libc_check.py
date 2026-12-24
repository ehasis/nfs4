"""End-of-build check of the C library calls (spec A06 T04, D10): the game's code calls its own functions.

usage: python -I tools/libc_check.py

src/include/nfs4_libc.h declares the C library functions that are the game's own, as nfs4_<name>. A call of the
system's one in the game's code (fopen instead of nfs4_fopen) compiles, and on Windows it even works: the paths break
on Linux, rand and qsort change the game on every system, and time escapes the headless clock. This looks for them in
the segment sources (src/game and src/lib, by tools/segnames.py) and in the files of src/runtime and src/headless that are the game's side, outside comments and strings: a call, or the function as
a value. A variable or a field with one of the names (time, access) is not a finding.
Exit 1 with the findings, 0 when clean."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from segnames import game_sources  # noqa: E402  (A12: the segment sources in any folder, at least 471)

OTHER = ['src/runtime/autodrive.c', 'src/runtime/quickrace.c', 'src/headless/headless_game.c']
HEADER = 'src/include/nfs4_libc.h'
# other names of the same functions in the system's libraries, and what stands for them
ALIASES = {'_stricmp': 'nfs4_stricmp', 'strcasecmp': 'nfs4_stricmp', '_strupr': 'nfs4_strupr', '_itoa': 'nfs4_itoa',
           '_access': 'nfs4_access', '_chmod': 'nfs4_chmod', '_mkdir': 'nfs4_mkdir', '_rmdir': 'nfs4_rmdir',
           '_unlink': 'nfs4_unlink', 'remove': 'nfs4_unlink', '_getcwd': 'nfs4_getcwd', '_getpid': 'nfs4_getpid',
           '_chsize': 'nfs4_chsize', 'ftruncate': 'nfs4_chsize', '_dos_getdiskfree': 'nfs4_dos_getdiskfree',
           '_fsopen': 'nfs4_fopen', 'freopen': 'nfs4_fopen', '_time64': 'nfs4_time', 'random': 'nfs4_rand'}
# functions also passed or cast as a value ((fn)qsort): names that no variable of the game has
VALUE = {'fopen', 'qsort', 'rand', 'srand', 'stricmp', 'unlink'}
TOK = re.compile(r'(/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')', re.S)


def own_names():
    with open(os.path.join(ROOT, HEADER), encoding='utf-8') as f:
        code = ''.join(TOK.split(f.read())[::2])
    names = {m[5:]: m for m in re.findall(r'\b(nfs4_\w+)\(', code)}
    return {**{k: v for k, v in names.items() if k != 'dos_getdiskfree'}, **ALIASES}


def main():
    own = own_names()
    if len(own) - len(ALIASES) < 15:
        print(f'libc: only {len(own) - len(ALIASES)} functions read from {HEADER}')
        return 1
    call = re.compile(r'(?<![\w.>])(' + '|'.join(sorted(own, key=len, reverse=True)) + r')\b(\s*\()?')
    bad = []
    files = game_sources() + [os.path.join(ROOT, f) for f in OTHER]
    for path in files:
        with open(path, encoding='utf-8', errors='replace') as f:
            parts = TOK.split(f.read())
        code = ''.join(p if k % 2 == 0 else re.sub(r'[^\n]', ' ', p) for k, p in enumerate(parts))
        for m in call.finditer(code):
            if m.group(2) or m.group(1) in VALUE:
                bad.append('%s:%d: %s: call %s' % (os.path.relpath(path, ROOT).replace(os.sep, '/'),
                                                   code.count('\n', 0, m.start()) + 1, m.group(1), own[m.group(1)]))
    for b in bad:
        print('libc:', b)
    if bad:
        print(f"libc: {len(bad)} calls of the system's function in the game's code ({HEADER}, spec A06)")
        return 1
    print(f"libc: the game's code calls its own C library functions ({len(files) - len(OTHER)} segment sources "
          f"+ {len(OTHER)})")
    return 0


if __name__ == '__main__':
    sys.exit(main())
