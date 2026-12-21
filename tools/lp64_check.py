"""End-of-build check of the integer sizes (spec R10a T02, D10): no `long` in a declaration of the code.

usage: python -I tools/lp64_check.py

`long` is 4 bytes on Win64 (LLP64) and 8 on Linux (LP64): a field, a variable, a parameter or a typedef of `long`
in the game, its data, the runtime or the platform would change size between the two systems without a warning (the
data block, the wire, the hashes of the headless traces). The 32-bit integers are `int`/`unsigned int` (the data
block, the game, the platform's interfaces) or the fixed types of <stdint.h>.

Looked at: every .c and .h under src/ and tests/unit/src/ (the unit tests, until A12 src/test/), outside comments
and strings. Allowed:
  - `long long` and `long double`;
  - a cast to `(long)` / `(unsigned long)`: the argument of a %ld / %lu of printf, whose value fits in 32 bits;
  - the files of ALLOW below, where `long` is the C library's or the system's own type.
Exit 1 with the findings, 0 when clean."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# file (relative to the top folder) -> why its `long` is allowed
ALLOW = {
    'src/platform/sdl_win32.c': 'Windows only (#ifdef _WIN32): the Win32 types',
    'tests/unit/src/sdl_net.c': 'the reference of the test is winsock (Windows) and the system sockets',
}
TOK = re.compile(r'(/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')', re.S)
LONG = re.compile(r'\b(unsigned\s+|signed\s+)?long\b(?!\s+(?:long|double|int\s+long)\b)')


def findings(path):
    text = open(path, encoding='utf-8', errors='replace').read()
    parts = TOK.split(text)
    code = ''.join(p if k % 2 == 0 else re.sub(r'[^\n]', ' ', p) for k, p in enumerate(parts))
    out = []
    for m in LONG.finditer(code):
        a, b = m.span()
        if re.search(r'\blong\s+$', code[:a]):                 # the second word of `long long`
            continue
        if re.search(r'\(\s*$', code[:a]) and re.match(r'\s*\)', code[b:]):   # a cast
            continue
        line = code.count('\n', 0, a) + 1
        out.append((line, text.split('\n')[line - 1].strip()))
    return out


def main():
    bad = []
    for top in ('src', os.path.join('tests', 'unit', 'src')):
        for d, _, files in os.walk(os.path.join(ROOT, top)):
            for f in sorted(files):
                if not f.endswith(('.c', '.h')):
                    continue
                rel = os.path.relpath(os.path.join(d, f), ROOT).replace('\\', '/')
                if rel in ALLOW:
                    continue
                bad += [f'{rel}:{n}: {t[:110]}' for n, t in findings(os.path.join(d, f))]
    for b in bad:
        print('lp64:', b)
    if bad:
        print(f'lp64: {len(bad)} declarations of long (spec R10a D10: int / unsigned int, or <stdint.h>)')
        sys.exit(1)
    print('lp64: no long in a declaration')


if __name__ == '__main__':
    main()
