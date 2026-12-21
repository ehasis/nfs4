"""End-of-build check of the product (spec A07 D11): no x87 nor MMX instruction in the exe.

The product (Clang, GCC, Linux) calculates with the C of src/include/cc.h and the libm of the system; only the x87
build of verification (X87=1) has the instructions of the original. This disassembles the exe and fails on an x87 or
MMX instruction, with the function and the object it came from (the link map), so that an asm, a long double or a
library function made of them does not come back unnoticed.

The start-up of the system may have a few, by name of the object (ALLOWED): they set the FPU up and calculate nothing.

Usage: python -I tools/nox87_check.py <exe> <linked.map>      (tools/build.sh calls it, but for X87=1)
Exit 1 with the findings, 0 when clean."""
import bisect
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from pe_image import LLD_BASE, map_kind, read_map_full  # noqa: E402

# objects of the toolchain with x87 in their start-up code: {end of the name of the module in the map: why}
ALLOWED = {
    'CRT_fp10.o': 'the _fpreset of mingw, an fninit',
}
INSN = re.compile(r'^\s*([0-9a-f]+):\s+(\S.*)$')
# every mnemonic of the x87 starts with f (objdump prints fwait as wait or fwait); fs is a prefix, fxsave and fxrstor
# save the state of the SSE too
X87 = re.compile(r'^(?:f(?!s\b|xsave|xrstor)[a-z0-9]+|wait|emms)\b|%mm[0-7]\b')


def objdump():
    if sys.platform == 'win32':
        return os.path.join(ROOT, 'ext', 'llvm-mingw', 'bin', 'llvm-objdump.exe')
    return 'objdump'


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    exe, mapfile = sys.argv[1:]
    r = subprocess.run([objdump(), '-d', '--no-show-raw-insn', exe], capture_output=True, text=True, errors='replace')
    if r.returncode != 0:
        sys.exit('nox87: %s\n%s' % (exe, r.stderr[:2000]))
    n, found = 0, []
    for line in r.stdout.splitlines():
        m = INSN.match(line)
        if not m:
            continue
        n += 1
        if X87.search(m.group(2)):
            found.append((int(m.group(1), 16), ' '.join(m.group(2).split())))
    if n < 100000:                              # the game has some 500,000: the disassembly failed
        sys.exit('nox87: only %d instructions read from %s' % (n, exe))
    syms, segs = read_map_full(mapfile, LLD_BASE if map_kind(mapfile) == 'coff' else 0)
    secs = sorted((a, a + size, name.rsplit(':(', 1)[0]) for name, cls, _, a, size in segs if cls == 'in' and size)
    starts = [s[0] for s in secs]
    funcs = sorted((a, name) for a, name, _ in syms)
    fstarts = [f[0] for f in funcs]
    allowed, bad = {}, {}
    for a, insn in found:
        i = bisect.bisect_right(starts, a) - 1
        mod = secs[i][2] if i >= 0 and a < secs[i][1] else '?'
        why = next((k for k in ALLOWED if mod.endswith(k)), None)
        if why:
            allowed[why] = allowed.get(why, 0) + 1
            continue
        j = bisect.bisect_right(fstarts, a) - 1
        key = (mod, funcs[j][1] if j >= 0 else '?')
        bad.setdefault(key, []).append((a, insn))
    for (mod, func), v in sorted(bad.items()):
        print('nox87: %s (%s): %d instructions, the first at 0x%x: %s' % (func, mod, len(v), v[0][0], v[0][1]))
    if bad:
        sys.exit('nox87: %d x87 or MMX instructions in the product (spec A07 D11: cc.h has the C forms)'
                 % sum(map(len, bad.values())))
    print('nox87: no x87 instruction in %d, but for the start-up of the system (%s)'
          % (n, ', '.join('%s %d' % kv for kv in sorted(allowed.items())) or 'none'))


if __name__ == '__main__':
    main()
