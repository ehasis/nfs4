"""Coverage of the headless network: which code of the game (src/game) the scripts run.

Builds (with --build) an instrumented headless exe in build/cov-headless-sdl (Clang source-based coverage,
-fprofile-instr-generate -fcoverage-mapping on the game code only, through NFS4_GAME_OPT; NFS4_COVERAGE makes
headless.c write the profile before a kill or a failure ends the process; the product and the network's builds are
not touched), runs the network's scripts on it (each with its directives, its trace checked
against tests/headless/ref-sse so the coverage is that of the same run), and writes the report in build/coverage/:
    report.md        totals, per segment, per script (its time, and the functions, regions and lines only that
                     script runs), the largest dead functions
    functions.tsv    every function of src/game: segment, name, address (names.tsv), regions, lines, runs, scripts

    python -I tools/coverage.py --build            # build, run every script, report
    python -I tools/coverage.py                    # run every script on the exe already built, report
    python -I tools/coverage.py --report-only      # only the report, from the profiles of the last run
    python -I tools/coverage.py race.txt split.txt # only these scripts (the report covers the profiles there are)
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import headless_check as hc  # noqa: E402

OUT = os.path.join(ROOT, 'build', 'cov-headless-sdl')
EXE = os.path.join(OUT, 'nfs4_static.exe')
COV = os.path.join(ROOT, 'build', 'coverage')
PROF = os.path.join(COV, 'prof')
LLVM = os.path.join(ROOT, 'ext', 'llvm-mingw', 'bin')
TIMES = os.path.join(COV, 'times.json')   # seconds of each script's run, kept for --report-only
SEGFILE = re.compile(r'src[\\/](?:game|lib)[\\/](?:[^\\/]+[\\/])*seg(\d{3})_([^\\/]+)\.c$')   # any folder (A12)


def build():
    bash = shutil.which('bash') or 'bash'
    script = ('source tools/toolenv.sh && $NFS4_PY -I tools/gen_re.py protos >/dev/null && '
              'cmake -S . -B build/cov-headless-sdl -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/llvm-mingw-x86_64.cmake '
              '-DNFS4_HEADLESS=ON "-DNFS4_GAME_OPT=-O2;-fprofile-instr-generate;-fcoverage-mapping" '
              '-DNFS4_X87=OFF -DCMAKE_EXE_LINKER_FLAGS=-fprofile-instr-generate -DCMAKE_C_FLAGS=-DNFS4_COVERAGE '
              '>/dev/null && '
              'cmake --build build/cov-headless-sdl')
    env = dict(os.environ, PATH=os.path.dirname(bash) + os.pathsep + os.environ.get('PATH', ''))
    r = subprocess.run([bash, '-c', script], cwd=ROOT, env=env)
    if r.returncode:
        sys.exit('build failed')


def run_script(sname):
    """Runs one script on the instrumented exe; its profile in build/coverage/prof/<script>.profdata."""
    script = os.path.join(hc.TESTS, sname)
    d = hc.directives(script)
    base = os.path.splitext(sname)[0]
    for f in os.listdir(PROF):
        if f.startswith(base + '-') and f.endswith('.profraw'):
            os.remove(os.path.join(PROF, f))
    trace = os.path.join(COV, base + '.trace')
    chans = d['channels']
    cmd = [sys.executable, '-I', 'tools/headless_run.py', script, '--det', '--timeout', str(d['timeout']),
           '--trace', trace, '--channels', chans, '--exe', EXE]
    if d['ini']:
        cmd += ['--ini', d['ini']]
    env = dict(os.environ, **d['env'])
    env['LLVM_PROFILE_FILE'] = os.path.join(PROF, base + '-%p.profraw')
    t0 = time.monotonic()
    r = hc.run(cmd, env)
    secs = time.monotonic() - t0
    times = {}
    if os.path.exists(TIMES):
        with open(TIMES, encoding='utf-8') as f:
            times = json.load(f)
    times[base] = round(secs, 1)
    with open(TIMES, 'w', encoding='utf-8', newline='') as f:
        json.dump(times, f, indent=1, sort_keys=True)
    out = r.stdout + r.stderr
    m = re.search(r'exit code: (\S+)', out)
    code = m.group(1) if m else '?'
    raws = [os.path.join(PROF, f) for f in os.listdir(PROF) if f.startswith(base + '-') and f.endswith('.profraw')]
    status = []
    if code != '0':
        status.append('exit code %s' % code)
    if not raws:
        status.append('no profile')
    else:
        subprocess.run([os.path.join(LLVM, 'llvm-profdata'), 'merge', '-o',
                        os.path.join(PROF, base + '.profdata')] + raws, check=True)
    if os.path.exists(trace):
        with open(trace, encoding='utf-8', errors='replace') as f:
            got = hc.by_channel(f.read().splitlines())
        with open(os.path.join(hc.REF_SSE, base + '.trace'), encoding='utf-8', errors='replace') as f:
            want = hc.by_channel(f.read().splitlines())
        tol = dict(d['tol'])
        bad = [c for c in chans if hc.compare(want.get(c, []), got.get(c, []), tol.get(c, 0)) is not None]
        if bad:
            status.append('trace differs from ref-sse in ' + ''.join(bad))
    else:
        status.append('no trace')
    print('%-22s %5.1fs %s' % (sname, secs, '; '.join(status) or 'ok (trace = ref-sse)'))
    sys.stdout.flush()
    return not status


def names_by_name():
    out = {}
    with open(os.path.join(ROOT, 'symbols', 'names.tsv'), encoding='utf-8') as f:
        next(f)
        for line in f:
            p = line.rstrip('\n').split('\t')
            if len(p) >= 2:
                out.setdefault(p[1], p[0])
    return out


def entries(profdata):
    """{function name: entry count} of a profile (static functions as 'file.c:name')."""
    r = subprocess.run([os.path.join(LLVM, 'llvm-profdata'), 'show', '--all-functions', profdata],
                       capture_output=True, text=True, check=True)
    out, name = {}, None
    for line in r.stdout.splitlines():
        m = re.match(r'  (\S.*):$', line)
        if m:
            name = m.group(1)
            continue
        m = re.match(r'    Function count: (\d+)', line)
        if m and name:
            out[name] = int(m.group(1))
    return out


def export(profdata):
    """The functions of src/game in llvm-cov's export of a profile."""
    r = subprocess.run([os.path.join(LLVM, 'llvm-cov'), 'export', EXE, '-instr-profile=' + profdata,
                        '-skip-expansions', '-format=text'], capture_output=True, text=True, check=True)
    return [fn for fn in json.loads(r.stdout)['data'][0]['functions'] if SEGFILE.search(fn['filenames'][0])]


def code_regions(fn):
    """Regions of the function's own file (fileId 0), code regions only (kind 0)."""
    return [g for g in fn['regions'] if g[5] == 0 and g[7] == 0]


def hit_sets(profdata):
    """(regions, lines) a profile runs: {(function, region index)} and {(file, line)}."""
    regs, lines = set(), set()
    for fn in export(profdata):
        for i, g in enumerate(code_regions(fn)):
            if g[4]:
                regs.add((fn['name'], i))
                for ln in range(g[0], g[2] + 1):
                    lines.add((fn['filenames'][0], ln))
    return regs, lines


def report(scripts):
    profs = [(s, os.path.join(PROF, os.path.splitext(s)[0] + '.profdata')) for s in scripts]
    profs = [(s, p) for s, p in profs if os.path.exists(p)]
    merged = os.path.join(COV, 'all.profdata')
    subprocess.run([os.path.join(LLVM, 'llvm-profdata'), 'merge', '-o', merged] + [p for _, p in profs], check=True)
    per_script = {s: entries(p) for s, p in profs}
    hits = {s: hit_sets(p) for s, p in profs}
    times = {}
    if os.path.exists(TIMES):
        with open(TIMES, encoding='utf-8') as f:
            times = json.load(f)
    addr = names_by_name()
    funcs = []
    for fn in export(merged):
        m = SEGFILE.search(fn['filenames'][0])
        name = fn['name']
        short = name.split(':', 1)[1] if ':' in name and name.split(':', 1)[0].endswith('.c') else name
        regs = code_regions(fn)
        lines = set()
        hit_lines = set()
        for g in regs:
            for ln in range(g[0], g[2] + 1):
                lines.add(ln)
        for g in regs:
            if g[4]:
                for ln in range(g[0], g[2] + 1):
                    hit_lines.add(ln)
        by = [os.path.splitext(s)[0] for s in per_script if per_script[s].get(name, 0)]
        funcs.append({'seg': m.group(1), 'slug': m.group(2), 'name': short, 'addr': addr.get(short, ''),
                      'count': fn['count'], 'regions': len(regs), 'hit': sum(1 for g in regs if g[4]),
                      'lines': len(lines), 'hit_lines': len(hit_lines), 'by': by})
    funcs.sort(key=lambda f: (f['seg'], f['name']))
    with open(os.path.join(COV, 'functions.tsv'), 'w', encoding='utf-8', newline='') as f:
        f.write('seg\tslug\tname\taddress\tregions\tregions_hit\tlines\tlines_hit\tentries\tscripts\n')
        for x in funcs:
            f.write('%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%s\n' % (x['seg'], x['slug'], x['name'], x['addr'],
                    x['regions'], x['hit'], x['lines'], x['hit_lines'], x['count'], ','.join(x['by'])))

    def pct(a, b):
        return '%.1f%%' % (100.0 * a / b) if b else '-'
    nf = len(funcs)
    nfh = sum(1 for x in funcs if x['count'])
    nr = sum(x['regions'] for x in funcs)
    nrh = sum(x['hit'] for x in funcs)
    nl = sum(x['lines'] for x in funcs)
    nlh = sum(x['hit_lines'] for x in funcs)
    md = ['# Coverage of the headless network (src/game)', '',
          'Scripts: %s.' % ', '.join(s for s, _ in profs), '',
          '| | total | run | % |', '|---|---:|---:|---:|',
          '| functions | %d | %d | %s |' % (nf, nfh, pct(nfh, nf)),
          '| lines | %d | %d | %s |' % (nl, nlh, pct(nlh, nl)),
          '| regions | %d | %d | %s |' % (nr, nrh, pct(nrh, nr)), '',
          'The reading threads (`stream`, `aio`, `elist`) run outside the deterministic clock: their regions '
          'vary a little between runs (±2 in all); functions and lines do not.', '']
    # per script: its time; functions, regions and lines it runs, and those only that script runs
    md += ['## Per script', '',
           '"Only it": what no other script of the list runs (whole functions, regions and lines).', '',
           '| script | time (s) | functions | only it | regions | only it | lines '
           '| only it |',
           '|---|---:|---:|---:|---:|---:|---:|---:|']
    for s, _ in profs:
        b = os.path.splitext(s)[0]
        mine = [x for x in funcs if b in x['by']]
        only = [x for x in mine if x['by'] == [b]]
        regs, lines = hits[s]
        oregs = set(regs)
        olines = set(lines)
        for o in hits:
            if o != s:
                oregs -= hits[o][0]
                olines -= hits[o][1]
        t = times.get(b)
        md.append('| %s | %s | %d | %d | %d | %d | %d | %d |' % (b, '%.1f' % t if t is not None else '-', len(mine),
                  len(only), len(regs), len(oregs), len(lines), len(olines)))
    tt = [times[os.path.splitext(s)[0]] for s, _ in profs if os.path.splitext(s)[0] in times]
    if tt:
        md.append('| **total** | %.1f | | | | | | |' % sum(tt))
    md.append('')
    # per segment
    segs = {}
    for x in funcs:
        s = segs.setdefault((x['seg'], x['slug']), [0, 0, 0, 0])
        s[0] += 1
        s[1] += 1 if x['count'] else 0
        s[2] += x['lines']
        s[3] += x['hit_lines']
    md += ['## Segments with the most lines not run', '',
           '| seg | slug | functions | run | lines | run | % lines | dead lines |',
           '|---|---|---:|---:|---:|---:|---:|---:|']
    for (seg, slug), s in sorted(segs.items(), key=lambda kv: -(kv[1][2] - kv[1][3]))[:80]:
        md.append('| %s | %s | %d | %d | %d | %d | %s | %d |' % (seg, slug, s[0], s[1], s[2], s[3],
                                                                 pct(s[3], s[2]), s[2] - s[3]))
    md.append('')
    zero = [k for k, s in segs.items() if s[1] == 0]
    md += ['## Segments with no function run (%d of %d)' % (len(zero), len(segs)), '',
           ', '.join('%s_%s (%d lines)' % (k[0], k[1], segs[k][2])
                     for k in sorted(zero, key=lambda k: -segs[k][2])), '']
    dead = sorted((x for x in funcs if not x['count']), key=lambda x: -x['lines'])[:100]
    md += ['## The 100 largest functions never run', '', '| seg | function | address | lines |',
           '|---|---|---|---:|']
    for x in dead:
        md.append('| %s_%s | %s | %s | %d |' % (x['seg'], x['slug'], x['name'], x['addr'], x['lines']))
    with open(os.path.join(COV, 'report.md'), 'w', encoding='utf-8', newline='') as f:
        f.write('\n'.join(md) + '\n')
    print('functions %d/%d (%s), lines %d/%d (%s), regions %d/%d (%s)' % (nfh, nf, pct(nfh, nf), nlh, nl,
          pct(nlh, nl), nrh, nr, pct(nrh, nr)))
    print('report: %s' % os.path.relpath(os.path.join(COV, 'report.md'), ROOT))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', action='store_true', help='build the instrumented exe first')
    ap.add_argument('--report-only', action='store_true', help='no runs: only the report of the profiles there are')
    ap.add_argument('scripts', nargs='*', help='scripts of tests/headless (default: the network\'s)')
    a = ap.parse_args()
    scripts = a.scripts or hc.SCRIPTS
    os.makedirs(PROF, exist_ok=True)
    if a.build:
        build()
    ok = True
    if not a.report_only:
        for s in scripts:
            ok = run_script(s) and ok
    report(hc.SCRIPTS if not a.scripts else scripts)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
