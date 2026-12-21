"""The guard of the x87 build of x86-64 (spec R09b T01, D18).

In the build with -mno-sse a float or double argument or result goes in an integer register, but the UCRT, SDL and
Win32 expect it in an SSE register: such a call has to go through the SSE shim (src/include/x87_shim.h,
src/runtime/x87_shim.c). This lists the external functions that the objects of the build call (undefined in them, defined
in none), takes their prototypes from the system headers (the clang AST of one file that includes them all) and fails
on one with a float or double by value that the shim does not cover. Variadic arguments need nothing: in the Windows
x64 ABI a variadic double goes in the integer register.

Usage: python -I tools/x87_scan.py <build folder>      (tools/build.sh calls it for X87=1 HEADLESS=1)
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# the objects compiled with -mno-sse (all but the shim's own)
TARGETS = ('nfs4_game.dir', 'nfs4_core.dir', 'nfs4_plat.dir')     # the null driver: in nfs4_plat (R10a)
# the system headers the sources include (grep of #include <...> in src/)
HEADERS = ['windows.h', 'winsock.h', 'tlhelp32.h', 'stdio.h', 'stdlib.h', 'string.h', 'strings.h', 'math.h',
           'stdarg.h', 'io.h', 'ctype.h', 'time.h', 'malloc.h', 'direct.h', 'process.h', 'wchar.h', 'sys/stat.h',
           'setjmp.h', 'errno.h', 'stdint.h', 'SDL3/SDL.h']
FLOATS = {'float', 'double', 'long double', '_Float16', '__float128'}


def tool(name):
    return os.path.join(ROOT, 'ext', 'llvm-mingw', 'bin', name)


def objects(build):
    out = []
    for t in TARGETS:
        d = os.path.join(build, 'CMakeFiles', t)
        for dp, _, fs in os.walk(d):
            out += [os.path.join(dp, f) for f in fs if f.endswith('.obj')]
    return out


def nm(objs, flag):
    syms = set()
    for i in range(0, len(objs), 100):
        r = subprocess.run([tool('llvm-nm.exe'), flag, '-j'] + objs[i:i + 100], capture_output=True, text=True)
        syms |= {s for s in r.stdout.split() if not s.endswith(':')}
    return syms


def split_top(s):
    """split the parameter list at the commas of depth 0"""
    parts, depth, cur = [], 0, ''
    for ch in s:
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def float_parts(ftype):
    """the return type and the parameters of a function type that are a float by value"""
    i = ftype.index('(')
    ret, params = ftype[:i].strip(), ftype[i + 1:ftype.rindex(')')]
    bad = []
    if ret in FLOATS:
        bad.append('return ' + ret)
    for k, p in enumerate(split_top(params)):
        if p in FLOATS:
            bad.append('arg %d %s' % (k + 1, p))
    return bad


def prototypes(build):
    sdl = os.path.join(ROOT, 'ext', 'sdl3-mingw', 'SDL3-3.4.20', 'x86_64-w64-mingw32', 'include')
    src = os.path.join(build, 'x87_scan_headers.c')
    with open(src, 'w', newline='') as f:
        f.write(''.join('#include <%s>\n' % h for h in HEADERS))
    r = subprocess.run([tool('x86_64-w64-mingw32-clang.exe'), '-fsyntax-only', '-mno-sse', '-I' + sdl,
                        '-Xclang', '-ast-dump', src], capture_output=True, text=True, errors='replace')
    if r.returncode != 0:
        sys.exit('x87_scan: the headers do not compile:\n' + r.stderr[:2000])
    protos = {}
    # "FunctionDecl 0x... <...> col:N [used] name 'type'[:'canonical']"
    for m in re.finditer(r"FunctionDecl 0x[0-9a-f]+ .*? (\w+) '([^']*)'(?::'([^']*)')?", r.stdout):
        name, typ, canon = m.group(1), m.group(2), m.group(3)
        protos.setdefault(name, canon or typ)
    return protos


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    build = sys.argv[1]
    objs = objects(build)
    if not objs:
        sys.exit('x87_scan: no object in ' + build)
    ext = nm(objs, '-u') - nm(objs, '--defined-only')
    protos = prototypes(build)
    bad, unknown = [], []
    for s in sorted(ext):
        name = s[6:] if s.startswith('__imp_') else s
        if name.startswith('x87shim_'):
            continue
        t = protos.get(name)
        if t is None:
            if not name.startswith('_'):     # _-names: helpers of the compiler and the CRT start-up
                unknown.append(name)
            continue
        parts = float_parts(t) if '(' in t else []
        if parts:
            bad.append((name, t, parts))
    n_bad = 0
    for name, t, parts in bad:
        print('x87_scan: %s %s: %s' % (name, t, ', '.join(parts)))
        n_bad += 1
    if unknown:
        print('x87_scan: %d external names without a prototype in the headers (not functions of them): %s'
              % (len(unknown), ' '.join(unknown)))
    print('x87_scan: %d external functions called, %d with a float by value' % (len(ext), n_bad))
    if n_bad:
        sys.exit('x87_scan: calls with a float that leave the x87 build: put them in the shim (x87_shim.h/.c)')


if __name__ == '__main__':
    main()
