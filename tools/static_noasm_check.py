"""End-of-build check of the static build (spec R06 T11): no assembly and no `naked` shim of the game.

usage: python -I tools/static_noasm_check.py <linked.map>

  - no `.asm` file under src/ (the game, the runtime, the platform);
  - no module of the link map comes from an assembly file of ours (the wasm objects of the old builds were
    `*_asm.obj`; the Open Watcom libraries keep their own);
  - no `__declspec(naked)` in the segment sources (src/game, src/lib, any folder; A12) nor in the runtime and the
    headless mode (src/runtime/*.c, src/headless/*.c; src/re until A12). Until spec R07 the shims of the original
    register conventions lived in the game under `#if RE_SHIMS`, for nfs4re.dll and the difftest (spec R06,
    D2/D5); they went with them. Until spec R08a the calls to the C library went through generated `naked` jumps
    (re_thunks.c): no module of that name in the link either.
The platform's own `naked` helpers (src/platform/sdl_win32.c: import probe and trap) were not game shims and were
outside the scope of D5; they went with the i686 build (spec R09c).
Exit 1 with the findings, 0 when clean."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from segnames import game_sources  # noqa: E402


def naked_in(path):
    """Lines with __declspec(naked)."""
    return [f'{os.path.relpath(path, ROOT)}:{no}: {line.strip()[:100]}'
            for no, line in enumerate(open(path, encoding='utf-8', errors='replace'), 1) if '__declspec(naked)' in line]


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    bad = []
    for d, _, files in os.walk(os.path.join(ROOT, 'src')):
        bad += [f'{os.path.relpath(os.path.join(d, f), ROOT)}: an assembly file' for f in files
                if f.lower().endswith('.asm')]
    # our objects only: the Open Watcom libraries (lib386/*.lib(module.asm)) have assembly of their own
    for m in re.finditer(r'(\S+_asm\.obj|\S+\.asm)\b', open(sys.argv[1], encoding='utf-8', errors='replace').read()):
        if '.lib(' not in m.group(1):
            bad.append(f'{sys.argv[1]}: module {m.group(1)}')
    segs = game_sources()                   # A12: the segment sources in any folder of src/game and src/lib
    rt = [os.path.join(ROOT, 'src', d, f) for d in ('runtime', 'headless')
          for f in sorted(os.listdir(os.path.join(ROOT, 'src', d))) if f.endswith('.c')]
    for f in segs + rt:
        bad += naked_in(f)
    if re.search(r'\bre_thunks\.obj\b', open(sys.argv[1], encoding='utf-8', errors='replace').read()):
        bad.append(f'{sys.argv[1]}: module re_thunks.obj (the C library goes through src/runtime/nfs4_libc.c)')
    for b in sorted(set(bad)):
        print('noasm:', b)
    if bad:
        print(f'noasm: {len(set(bad))} findings (spec R06: the static build has no assembly and no naked shim)')
        sys.exit(1)
    print(f'noasm: no assembly and no naked shim in the static build ({len(segs)} segment sources)')


if __name__ == '__main__':
    main()
