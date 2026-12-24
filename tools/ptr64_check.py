"""Check of a group of files during the conversion of the spec R09b (the lots of T06-T08, D25): what an agent runs on
its own files, without touching what the other agents share (src/include, build/unit/x64_check*, slots.tsv).

usage: python -I tools/ptr64_check.py --agent NAME [--quiet] file.c ...
  --agent NAME  the agent's work dir: build/agents/NAME
  --quiet       only the summary lines

Until spec R09c a first step compiled each file and its version at a revision by Clang i686 and required the same
object (D20 of spec R09b); it went with the i686 build (the tag i686-final).
1. x86-64, normal and headless: every error is listed (a pointer field of
   an embedded type read as a member, a constant P64_<T>_<off> that does not exist: the offset is not a pointer slot
   of T).
2. The places of the scan (tools/ptr64_scan.py) in these files that are still pending: printed with file:line.

Exit code 0 when every file has no x86-64 error and no pending place.
"""
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, 'ext', 'llvm-mingw', 'bin')
COMMON = ('-O0 -funsigned-char -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -ffp-contract=off '
          '-Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types '
          '-Werror=return-type -Werror=implicit-int -fno-caret-diagnostics').split()
GAME = ('-fshort-enums -fno-builtin-bcopy -Wno-format -Wno-format-security -Wno-format-extra-args '
        '-Wno-pointer-sign').split()
X64 = '-ferror-limit=0 -fsyntax-only'.split()


def sdl_inc():
    base = glob.glob(os.path.join(ROOT, 'ext', 'sdl3-mingw', 'SDL3-*'))
    if not base:
        return []
    return ['-I' + os.path.join(base[0], 'x86_64-w64-mingw32', 'include')]


def group_flags(path):
    p = '/' + path.replace('\\', '/')
    if '/src/game/' in p or '/src/lib/' in p or p.endswith(('autodrive.c', 'quickrace.c')) or p.endswith('headless_game.c'):
        return GAME + ['-Isrc/headless']
    if '/src/platform/' in p:
        return sdl_inc()
    return ['-Isrc/headless']


def run(cmd):
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors='replace')
    return r.returncode, r.stdout, r.stderr


def main():
    args = sys.argv[1:]
    if '--agent' not in args:
        print(__doc__)
        return 2
    i = args.index('--agent')
    agent = args[i + 1]
    del args[i:i + 2]
    quiet = '--quiet' in args
    files = [a.replace('\\', '/') for a in args if not a.startswith('--')]
    if not files:
        print(__doc__)
        return 2
    for f in files:
        if not os.path.isfile(os.path.join(ROOT, f)):
            print('ptr64_check: no such file: %s' % f)
            return 2
    work = os.path.join('build', 'agents', agent)
    os.makedirs(os.path.join(ROOT, work), exist_ok=True)
    inc = os.path.join(ROOT, 'src', 'include', 'data', 'nfs4_funcs.h')
    if not os.path.exists(inc):
        run([sys.executable, '-I', 'tools/gen_re.py', 'protos'])
    incs = ['-Isrc/include', '-Isrc/include/platform', '-Isrc/include/data']
    cc64 = os.path.join(BIN, 'x86_64-w64-mingw32-clang.exe')
    jobs = []
    for f in files:
        hl = ['-DNFS4_HEADLESS'] if os.path.basename(f) in ('headless_game.c', 'headless.c') else []
        jobs.append((f, 'x64', COMMON + X64 + incs + group_flags(f) + hl))
        if not hl:
            jobs.append((f, 'x64-headless', COMMON + X64 + incs + group_flags(f) + ['-DNFS4_HEADLESS']))

    def x64(j):
        rc, out, err = run([cc64] + j[2] + [j[0]])
        return j[0], j[1], [ln for ln in err.splitlines() if ': error: ' in ln]
    with ThreadPoolExecutor(max_workers=8) as ex:
        res = list(ex.map(x64, jobs))
    rc, out, err = run([sys.executable, '-I', 'tools/ptr64_scan.py', 'list'] + [os.path.basename(f) for f in files])
    pending = [ln for ln in out.splitlines() if ln.strip()]
    bad = 0
    lines = []
    for f in files:
        err64 = sorted({ln for ff, mode, m in res if ff == f for ln in m})
        pend = [ln for ln in pending if ln.split(':')[0] == os.path.basename(f)]
        ok = not err64 and not pend
        bad += not ok
        lines.append('%s %s: x86-64 errors %d, pending places %d'
                     % ('ok  ' if ok else 'FAIL', f, len(err64), len(pend)))
        if not quiet:
            lines += ['    x64:  ' + ln for ln in err64[:40]]
            lines += ['    scan: ' + ln for ln in pend[:80]]
    print('\n'.join(lines))
    print('ptr64_check: %d of %d files clean' % (len(files) - bad, len(files)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
