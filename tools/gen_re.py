"""Code generators of the build (tools/build.sh). Until spec R07 also of the incremental rebuild (nfs4re.dll: the
`hooks` table) and of the difftest (`tests`), which went with the compatibility with the original.

  python -I tools/gen_re.py protos [out_dir]
      symbols/names.tsv -> src/include/data/nfs4_funcs.h (prototypes of the game's functions). Until spec R08a
      T04 also src/include/nfs4_fnsyms.h (address-only aliases for the RE_FN macro of re.h).
      Names that Open Watcom's own headers declare (libc) are skipped: recompiled code uses the
      system's headers for those, and the game's own ones are in src/include/nfs4_libc.h (by hand since spec
      A06; until then generated here).
      Since spec R08c (T06, D40) those names are the frozen list symbols/static/libc_names.txt.
      The header is test-compiled (Clang x86-64, syntax only); signatures that don't compile are commented out.

      [out_dir] defaults to src/include/data. Fixes in symbols/sigfix/segNNN.tsv (address,
      convention, signature, evidence) override names.tsv until they are merged; with the environment variable
      NFS4_SIGFIX_ONLY=seg003,seg045 only those files (spec R09a: an agent's own segments, tools/r09_check.py).

  python -I tools/gen_re.py globals
      symbols/globals.{agents,dynimports}.tsv -> src/include/data/nfs4_globals.h: every named global
      with a known type becomes a macro `name` that reads the game's variable.
      Unnamed or untyped globals are declared in the source file that uses them:
          #define DAT_005c3934 DATA(unsigned int, 0x5c3934)

  python -I tools/gen_re.py libc-names
      Writes symbols/static/libc_names.txt again from Open Watcom's headers (ext/openwatcom/h, kept on disk for
      the queries of the original, D46): the names of names.tsv that they declare as functions. For reference
      only (the list is frozen since the tag ow-final).

Needs Clang x86-64 in ext/llvm-mingw (tools/toolenv.sh; Clang i686 until spec R09c), not Open Watcom (spec R08c T06).
"""
import csv, os, re, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIBC_NAMES = os.path.join(ROOT, 'symbols/static/libc_names.txt')
# the Clang of llvm-mingw on Windows, the system's on Linux (spec R10a)
CLANG = os.environ.get('NFS4_CLANG') or (os.path.join(ROOT, 'ext/llvm-mingw/bin/x86_64-w64-mingw32-clang')
                                         if os.name == 'nt' else 'clang')
NAMES = os.path.join(ROOT, 'symbols/names.tsv')
INC = os.path.join(ROOT, 'src/include/data')     # the generated headers (A12, D11)
INCS = [os.path.join(ROOT, d) for d in ('src/include', 'src/include/platform', 'src/include/data')]

TYPEMAP = {'uint': 'unsigned int', 'uchar': 'unsigned char', 'ushort': 'unsigned short',
           'float10': 'double', 'byte': 'unsigned char', 'ulong': 'unsigned long',
           'undefined': 'unsigned char', 'undefined1': 'unsigned char', 'undefined2': 'unsigned short',
           'undefined4': 'unsigned int', 'bool': 'int', 'dword': 'unsigned int', 'word': 'unsigned short',
           'u_short': 'unsigned short', 'u_long': 'unsigned long', 'longlong': 'long long', 'ulonglong': 'unsigned long long', 'sbyte': 'signed char'}
SKIP = {'main', 'WinMain', 'DllMain'}

SIGFIX = os.path.join(ROOT, 'symbols/sigfix')


def read_sigfix():
    """Signature fixes proposed during recompilation, one file per segment (not yet merged into
    names.tsv). Columns: address, convention, signature, evidence."""
    fix = {}
    # NFS4_SIGFIX_ONLY=seg003,seg045: only those files (a batch agent's own segments, tools/r09_check.py, R09a)
    only = {x.strip() + '.tsv' for x in os.environ.get('NFS4_SIGFIX_ONLY', '').split(',') if x.strip()}
    if os.path.isdir(SIGFIX):
        for fn in sorted(os.listdir(SIGFIX)):
            if fn.endswith('.tsv') and (not only or fn in only):
                with open(os.path.join(SIGFIX, fn), encoding='utf-8') as f:
                    for r in csv.DictReader(f, delimiter='\t'):
                        # convention keep + empty signature = "no generated prototype" (struct by
                        # value of a type local to the segment); it must still override names.tsv
                        if r.get('address') and (r.get('signature') or r.get('convention') == 'keep'):
                            fix[r['address'].lower()] = (r.get('convention') or 'watcall', r['signature'], fn)
    return fix


def read_names(sigfix=True):
    with open(NAMES, encoding='utf-8') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    if sigfix:
        fix = read_sigfix()
        for r in rows:
            k = r['address'].lower()
            if k in fix:
                r['convention'], r['signature'] = fix[k][0], fix[k][1]
    return rows


def ow_declared():
    """The names of names.tsv that Open Watcom's headers declare as functions (libc, Win32 helpers): the frozen list
    symbols/static/libc_names.txt (spec R08c T06, D40)."""
    with open(LIBC_NAMES, encoding='utf-8') as f:
        return {ln.strip() for ln in f if ln.strip() and not ln.startswith('#')}


def ow_headers_declared():
    """Identifiers declared as functions by Open Watcom's headers (libc, Win32 helpers). Until spec R08c the source
    of ow_declared(); now only of `libc-names`."""
    h = os.path.join(os.environ.get('WATCOM', os.path.join(ROOT, 'ext/openwatcom')), 'h')
    names = set()
    for p in [os.path.join(h, f) for f in os.listdir(h)] + [os.path.join(h, 'nt', f) for f in os.listdir(os.path.join(h, 'nt'))]:
        if os.path.isfile(p):
            txt = open(p, encoding='latin-1').read()
            names.update(re.findall(r'\b([A-Za-z_]\w*)\s*\(', txt))
    return names


def c_sig(sig, conv):
    def rep(m):
        return TYPEMAP.get(m.group(0), m.group(0))
    s = re.sub(r'\b[A-Za-z_]\w*\b', rep, sig)
    if conv == 'cdecl':
        s = re.sub(r'^(.*?)\b([A-Za-z_]\w*)\s*\(', r'\1__cdecl \2(', s, count=1)
    return s + ';'


def libc_names():
    """libc-names: the list of ow_declared() again from Open Watcom's headers (for reference)."""
    owd = ow_headers_declared()
    names = sorted({r['name'] for r in read_names(sigfix=False) if r['name'] in owd})
    head = ['# libc_names.txt: the names of symbols/names.tsv that the headers of Open Watcom 2.0 declare as',
            '# functions (libc, Win32 helpers), frozen at the tag ow-final (spec R08c T06, D40). tools/gen_re.py',
            '# protos skips them in nfs4_funcs.h and routes the ones with state to src/runtime/nfs4_libc.c. Made by',
            '# python -I tools/gen_re.py libc-names; a new libc name of names.tsv is added here by hand.']
    with open(LIBC_NAMES, 'w', encoding='utf-8', newline='') as f:
        f.write('\n'.join(head + names) + '\n')
    print(f'libc-names: {len(names)} names -> {os.path.relpath(LIBC_NAMES, ROOT)}')


def compile_errors(path, header):
    """the lines of `header` (included by `path`) with a compile error in Clang x86-64 (syntax only, the flags of the
    game)"""
    r = subprocess.run([CLANG, '-funsigned-char', '-fshort-enums', '-fsyntax-only',
                        '-w', '-ferror-limit=0', *[f'-I{d}' for d in INCS], path], capture_output=True, text=True)
    bad = set()
    name = os.path.basename(header)
    for ln in (r.stdout + r.stderr).splitlines():
        m = re.match(r'(.*?):(\d+):\d+: (?:fatal )?error:', ln)
        if m and os.path.basename(m.group(1)) == name:
            bad.add(int(m.group(2)))
    if r.returncode != 0 and not bad:
        # an error outside the tested header (nfs4_types.h, a system header, the compiler itself): stop, or the header
        # would be written as good (spec R08c review 1)
        raise SystemExit(f'gen_re.py: {CLANG} failed outside {name}:\n{r.stdout + r.stderr}')
    return bad, r.stdout + r.stderr


def write_if_changed(path, text):
    """Writes text to path (as is, LF) only when it differs, so the file keeps its date: FAST=1 builds
    (build.sh) recompile what is older than the newest header."""
    try:
        with open(path, encoding='utf-8', newline='') as f:
            if f.read() == text:
                return
    except FileNotFoundError:
        pass
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


def protos(out_dir=None):
    owd = ow_declared()
    rows = read_names()
    head = ['/* nfs4_funcs.h: generated by tools/gen_re.py protos from symbols/names.tsv. Do not edit.',
            '   Prototypes of the original game functions (no keyword: the default convention of the compiler). */',
            '#ifndef NFS4_FUNCS_H', '#define NFS4_FUNCS_H', '#include "plat_win32.h"',
            '#include "nfs4_types.h"', '']
    body, skipped_libc = [], 0
    for r in sorted(rows, key=lambda r: int(r['address'], 16)):
        if not r['signature'] or r['name'] in SKIP or r['convention'] not in ('watcall', 'cdecl'):
            continue
        if r['name'] in owd:
            skipped_libc += 1
            continue
        body.append(f'{c_sig(r["signature"], r["convention"])}  /* {r["address"]} */')
    out_dir = out_dir or INC
    os.makedirs(out_dir, exist_ok=True)
    out = os.path.join(out_dir, 'nfs4_funcs.h')
    test = '%s.%d.tmp' % (out, os.getpid())     # builds of different folders may run at the same time (spec A13)
    bad_total = []
    for _ in range(10):
        txt = head + body + ['', '#endif', '']
        open(test, 'w', encoding='utf-8', newline='\n').write('\n'.join(txt))
        tmp = os.path.join(tempfile.mkdtemp(), 't.c')
        open(tmp, 'w').write(f'#include "{test}"\n')
        bad, log = compile_errors(tmp, test)
        bad = {b - len(head) - 1 for b in bad if len(head) < b <= len(head) + len(body)}
        if not bad:
            break
        for i in sorted(bad):
            if not body[i].startswith('/* BAD'):
                bad_total.append(body[i])
                body[i] = '/* BAD ' + body[i].replace('*/', '* /') + ' */'
    os.remove(test)
    write_if_changed(out, '\n'.join(txt))
    n = sum(1 for b in body if not b.startswith('/* BAD'))
    print(f'protos: {n} prototypes, {len(bad_total)} commented out (do not compile), '
          f'{skipped_libc} skipped (declared by OW headers) -> {os.path.relpath(out, ROOT)}')
    for b in bad_total[:20]:
        print('  BAD', b)


GLOBALS = [os.path.join(ROOT, 'symbols/globals.agents.tsv'),
           os.path.join(ROOT, 'symbols/globals.dynimports.tsv')]


def c_type_decl(t, name):
    """C declarator for a TSV type like 'Car*[16]', 'CarRecord*[5][50]', 'int'."""
    m = re.match(r'^([A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*)\s*(\**)\s*((?:\[\d+\])*)$', t.strip())
    if not m:
        return None
    base = TYPEMAP.get(m.group(1), m.group(1))
    return f'{base} {m.group(2)}{name}{m.group(3)}'


def globals_h():
    L = ['/* nfs4_globals.h: generated by tools/gen_re.py globals from symbols/globals.*.tsv. Do not edit.',
         '   Named globals of the original exe, as macros that read the variables of the game. */',
         '#ifndef NFS4_GLOBALS_H', '#define NFS4_GLOBALS_H', '#include "re.h"', '#include "nfs4_types.h"', '']
    n = untyped = 0
    seen = set()
    for f in GLOBALS:
        with open(f, encoding='utf-8') as fh:
            for r in csv.DictReader(fh, delimiter='\t'):
                name, t = r['name'], r['type'].strip()
                if not name or name in seen:
                    continue
                if t == 'ptr' or t.startswith('stdcall:'):
                    t = 'void*'
                if not t:
                    untyped += 1
                    continue
                d = c_type_decl(t, f'{name}_t')
                if d is None:
                    print(f'globals: cannot parse type {t!r} of {name}')
                    continue
                seen.add(name)
                L.append(f'typedef {d};')
                L.append(f'#define {name} (*({name}_t *)NFS4_VA({r["address"]}))')
                n += 1
    L += ['', '#endif', '']
    out = os.path.join(INC, 'nfs4_globals.h')
    open(out, 'w', encoding='utf-8', newline='\n').write('\n'.join(L))
    tmp = os.path.join(tempfile.mkdtemp(), 't.c')
    open(tmp, 'w').write(f'#include "{out}"\n')
    bad, log = compile_errors(tmp, out)
    print(f'globals: {n} typed globals ({untyped} untyped skipped) -> {os.path.relpath(out, ROOT)}'
          + ('' if not bad else f'; COMPILE ERRORS:\n{log}'))


def expand_lists(args):
    """@file arguments -> the paths listed in the file, one per line. The build scripts pass the source and object
    lists this way: with the slugs in the file names (R01) they no longer fit in a Windows command line (32K)."""
    out = []
    for x in args:
        if x.startswith('@'):
            with open(x[1:], encoding='utf-8') as f:
                out += [ln.strip() for ln in f if ln.strip()]
        else:
            out.append(x)
    return out


def main():
    a = expand_lists(sys.argv[1:])
    if not a:
        print(__doc__)
        return 1
    if a[0] == 'protos':
        protos(a[1] if len(a) > 1 else None)
    elif a[0] == 'globals':
        globals_h()
    elif a[0] == 'libc-names':
        libc_names()
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
