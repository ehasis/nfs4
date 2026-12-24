"""Regression test of the recompiled game: runs the headless scripts with the deterministic clock and compares their
traces with the references (docs/testing.md). Two networks since spec R09c (D38): the
product (x86-64 with SSE: the Clang build, and GCC as the cross-check) against tests/headless/ref-sse/, and the x87
build of x86-64 (--build x87) against tests/headless/ref/, the references that came from the i686 build (frozen; the
exact link with the original's floats).

The trace has channels, one letter at the start of each line (src/headless/headless.c, hl_trace_tick):
    M  frontend and the player's car, every tick that changed something
    C  every car of the race, every 16 simulation ticks
    R  render: hash of what the game handed the null THRASH driver, per quarter second
    A  audio: hash and level of what the game mixed (null sound driver on the virtual clock), per quarter second
    F  saved files: md5 of every file of the sandbox's SaveData the run changed (headless_run.py), at the end; the
       SDL build's config_sdl.dat shows as config.dat (spec A04)
Each channel is compared on its own, and a difference shows the first differing lines of each channel that differs,
so the area of a regression shows at once. Any change of behavior in the recompiled code changes some channel.

    python -I tools/headless_check.py              # builds the headless exe (HEADLESS=1 FAST=1) and checks
    python -I tools/headless_check.py --no-build   # checks the exe already built
    python -I tools/headless_check.py --jobs 1     # one script at a time (default up to 8, each in a sandbox of its own)
    python -I tools/headless_check.py --update     # the change is intended: writes the new references
    python -I tools/headless_check.py --channels M race.txt   # only channel M, only that script
    python -I tools/headless_check.py --skip C     # all channels but C
    python -I tools/headless_check.py --stress 10  # stress mode (spec A01): the stream scripts 10 times
    python -I tools/headless_check.py --build x87     # the x87 build (spec R09b D18): X87=1 HEADLESS=1 FAST=1,
                                                   # against tests/headless/ref (mandatory when the game code changes)
    python -I tools/headless_check.py --build gcc     # the GCC build (spec R08c D38; x86-64, R09c D43): GCC=1
                                                   # HEADLESS=1 FAST=1, its exe and null driver; ref-sse
    python3 -I tools/headless_check.py --build linux  # the Linux build (spec R10a, in the WSL; linux-gcc with GCC):
                                                   # the same ref-sse, exactly (D7). Started on Windows, the whole
                                                   # check goes to the WSL (tools/wsl.py)
    python -I tools/headless_check.py --build linux-arm64  # the ARM64 build, run by QEMU in the WSL (spec R11a):
                                                   # the same ref-sse; some minutes

Stress mode (--stress N): each run perturbs the order of the threads (NFS4H_STRESS=<seed>,<percent>, src/headless/headless.c:
yields and short sleeps after every aio request and every LeaveCriticalSection of the game), with another seed per
round, to bring races out. A race-free game makes the same trace as without it, so every check stays: a run fails on
an exit code, a fallback tick, an aio request that never ended or a channel that differs. Default scripts: those
with streams (boot_movies, split, career, race). --stress-pct sets the share of perturbed points (default 10),
--stress-seed the seed of the first round (default 1).

A script can start with directives (lines "#! <name> <value>"):
    #! ini Key=Value;Key=Value   [NFS4] overrides for the run (headless_run.py --ini)
    #! env NAME=Value;NAME=Value  environment of the run (e.g. NFS4H_MMX=0: the non-MMX code paths)
    #! timeout 300               watchdog of the run, in seconds (default 120)
    #! channels MC               the channels this script writes and checks (default all)
    #! savedata NAME             the run starts from the snapshot with the layer tests/headless/savedata-NAME over it
                                 (headless_run.py --savedata; checked against tests/headless/savedata-NAME.md5)
    #! tol C=0.001               tolerance: numbers in the lines of that channel may differ by this much (default
                                 exact; only for a channel measured to need it, with the reason next to it)

Each script must also exit with code 0 and need no tick of the clock fallback (a fallback tick means a wait without
a hook: the run is not deterministic). The references hold only for the SaveData snapshot they were made with
(tests/headless/savedata, checked against tests/headless/savedata.md5) and the game data of the Modern Patch.
Exit code: 0 all equal, 1 a difference or a failed run, 2 setup problem.
"""
import argparse
import hashlib
import os
import re
import queue
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from wsl import IS_LINUX, forward  # noqa: E402
TESTS = os.path.join(ROOT, 'tests', 'headless')
REF = os.path.join(TESTS, 'ref')
REF_SSE = os.path.join(TESTS, 'ref-sse')   # the SSE of x86-64 (spec R09c D38): clang and gcc
SCRIPTS = ['race.txt', 'race_quick.txt', 'race_nommx.txt', 'boot_movies.txt', 'options.txt', 'career.txt',
           'loadsave.txt', 'split.txt', 'race_auto.txt',
           # spec R05 T05: the modes, with the autopilot (spec A02) where the end of the race matters
           'tournament.txt', 'knockout.txt', 'career_auto.txt', 'pursuit_auto.txt', 'pursuit_getaway.txt',
           'pursuit_timetrap.txt', 'pursuit_cop.txt', 'testdrive.txt', 'garage.txt',
           # spec A09: screens and options the others do not run, by focus/click/answer
           'opt_controls.txt', 'opt_display.txt', 'race_snow.txt', 'race_options.txt',
           'car_screens.txt', 'save_names.txt', 'career_screens.txt']
STRESS_SCRIPTS = ['boot_movies.txt', 'split.txt', 'career.txt', 'race.txt']    # the ones with movie/music streams
SNAPSHOT = os.path.join(ROOT, 'tests', 'headless', 'savedata')
FAILS = os.path.join(ROOT, 'build', 'headless-fails')   # output of each failed run (outside the sandbox)
CHANNELS = 'MCRAF'              # every channel the trace can hold
NAMES = {'M': 'menu/player', 'C': 'cars', 'R': 'render', 'A': 'audio', 'F': 'saved files'}


def check_snapshot(top=SNAPSHOT, md5list='savedata.md5'):
    """The snapshot (or a layer of it) against its list in tests/headless: same files, same contents."""
    want = {}
    with open(os.path.join(TESTS, md5list), encoding='utf-8') as f:
        for line in f:
            md5, path = line.rstrip('\n').split(' *', 1)
            want[os.path.normpath(path)] = md5
    have = {}
    for d, _, files in os.walk(top):
        for name in files:
            p = os.path.join(d, name)
            with open(p, 'rb') as fh:
                have[os.path.normpath(os.path.relpath(p, top))] = hashlib.md5(fh.read()).hexdigest()
    return want == have


def run(cmd, env=None):
    return subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True, errors='replace')


def parse_tol(text, into):
    """'C=0.001 M=0.5' (or with commas) into {channel: tolerance}."""
    for item in re.split(r'[\s,]+', text.strip()):
        if item:
            ch, val = item.split('=', 1)
            into[ch.strip().upper()] = float(val)
    return into


def directives(path):
    """The '#! name value' lines of a script."""
    d = {'ini': '', 'env': {}, 'timeout': 120, 'channels': CHANNELS, 'tol': {}, 'savedata': ''}
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            m = re.match(r'#!\s*(\w+)\s+(.*\S)', line)
            if not m:
                continue
            name, val = m.group(1).lower(), m.group(2)
            if name == 'ini':
                d['ini'] = val
            elif name == 'env':
                for item in val.split(';'):
                    if '=' in item:
                        k, v = item.split('=', 1)
                        d['env'][k.strip()] = v.strip()
            elif name == 'timeout':
                d['timeout'] = int(val)
            elif name == 'channels':
                d['channels'] = ''.join(c for c in val.upper() if c in CHANNELS)
            elif name == 'tol':
                parse_tol(val, d['tol'])
            elif name == 'savedata':
                d['savedata'] = val
            else:
                raise SystemExit('%s: unknown directive #! %s' % (path, name))
    return d


def by_channel(lines):
    out = {}
    for line in lines:
        out.setdefault(line[:1], []).append(line)
    return out


NUM = re.compile(r'^-?\d+(\.\d+)?$')


def same(x, y, tol):
    """Two trace lines are the same: equal, or with a tolerance, every number within it and the rest equal."""
    if x == y:
        return True
    if not tol:
        return False
    a, b = x.split(), y.split()
    if len(a) != len(b):
        return False
    for p, q in zip(a, b):
        if p == q:
            continue
        if not (NUM.match(p) and NUM.match(q)) or abs(float(p) - float(q)) > tol:
            return False
    return True


def compare(want, got, tol):
    """The index of the first differing line of a channel, or None."""
    for i, (x, y) in enumerate(zip(want, got)):
        if not same(x, y, tol):
            return i
    if len(want) != len(got):
        return min(len(want), len(got))
    return None


def show_diff(want, got, first, tol, limit=4):
    shown = 0
    for i in range(first, max(len(want), len(got))):
        x = want[i] if i < len(want) else '(none)'
        y = got[i] if i < len(got) else '(none)'
        if same(x, y, tol):
            continue
        print('      line %d\n        ref: %s\n        now: %s' % (i + 1, x[:300], y[:300]))
        shown += 1
        if shown == limit:
            break


def run_jobs(a):
    """The scripts at the same time (spec A13): the exe is built once, before; every script is a check of its own
    (--no-build), in the sandbox of the worker that takes it. With more games than processors, a script of the menus can
    come out a tick off now and then (docs/testing.md, section 6), hence at most one job per three processors."""
    free = queue.Queue()
    for i in range(min(a.jobs, len(a.scripts))):
        free.put('%sj%d' % ('' if a.build == 'clang' else a.build.replace('-', '_'), i + 1))

    def one(sname):
        box = free.get()
        try:
            cmd = [sys.executable, '-I', 'tools/headless_check.py', '--no-build', '--jobs', '1', '--sandbox', box,
                   '--build', a.build, '--channels', a.channels, '--skip', a.skip, '--tol', a.tol]
            r = run(cmd + (['--update'] if a.update else []) + [sname])
            return r.returncode, (r.stdout + r.stderr).splitlines()
        finally:
            free.put(box)

    failed = 0
    with ThreadPoolExecutor(free.qsize()) as pool:
        # the longest first (by the size of the reference), printed in the order asked for
        ref = REF if a.build == 'x87' else REF_SSE

        def size(sname):
            path = os.path.join(ref, os.path.splitext(sname)[0] + '.trace')
            return os.path.getsize(path) if os.path.exists(path) else 0

        runs = {s: pool.submit(one, s) for s in sorted(a.scripts, key=size, reverse=True)}
        for code, lines in (runs[s].result() for s in a.scripts):
            failed += code != 0
            if lines and re.match(r'(OK|FAILED): \d+ of \d+ runs', lines[-1]):
                lines.pop()                     # the summary of one script
            print('\n'.join(lines), flush=True)
    n = len(a.scripts)
    print('%s: %d of %d runs (%d scripts)' % ('FAILED' if failed else 'OK', n - failed, n, n))
    return 1 if failed else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--no-build', action='store_true', help='check the headless exe already built')
    ap.add_argument('--build', default=None, choices=['clang', 'gcc', 'x87', 'linux', 'linux-gcc', 'linux-arm64'],
                    help='the build: clang (tools/build.sh, the product: x86-64 with SSE) and gcc (GCC=1, the '
                         'cross-check) against tests/headless/ref-sse; x87 (X87=1, the x87 build of verification, spec '
                         'R09b D18) against tests/headless/ref, the references of the i686 build (spec R09c D38); '
                         'linux (the default on Linux) and linux-gcc, the Linux builds (spec R10a), and linux-arm64, '
                         'the ARM64 build run by QEMU (spec R11a), against ref-sse')
    ap.add_argument('--update', action='store_true', help='write the traces of this run as the new references')
    ap.add_argument('--channels', default=CHANNELS, help='compare only these channels (letters; default all)')
    ap.add_argument('--skip', default='', help='do not compare these channels')
    ap.add_argument('--tol', default='', help='extra tolerances, "C=0.001 M=0.01" (see the doc of the file)')
    ap.add_argument('--stress', type=int, default=0, metavar='N',
                    help='stress mode: N rounds of the scripts, each run with its own seed (default '
                         'scripts: %s)' % STRESS_SCRIPTS)
    ap.add_argument('--stress-pct', type=int, default=10, help='stress mode: percent of the points perturbed')
    ap.add_argument('--stress-seed', type=int, default=1, help='stress mode: seed of the first round')
    ap.add_argument('--jobs', type=int, default=max(1, min(8, (os.cpu_count() or 1) // 3)), metavar='N',
                    help='scripts run at the same time, each worker in its own sandbox (spec A13; default: a '
                         'third of the processors, at most 8; the stress mode always runs one)')
    ap.add_argument('--sandbox', help=argparse.SUPPRESS)        # of a worker (run_jobs)
    ap.add_argument('scripts', nargs='*', help='scripts of tests/headless (default: %s)' % SCRIPTS)
    a = ap.parse_args()
    if a.build is None:
        a.build = 'linux' if IS_LINUX else 'clang'
    if a.build.startswith('linux') != IS_LINUX:
        if IS_LINUX:
            ap.error('--build %s is a Windows build' % a.build)
        return forward(__file__, sys.argv[1:])      # the Linux build runs in the WSL (spec R10a D19)
    if not a.scripts:
        a.scripts = STRESS_SCRIPTS if a.stress else SCRIPTS
    if a.stress and a.update:
        print('--stress makes no references: no --update')
        return 2
    # the only build since spec R07 (the Win32 one, 'normal', went with it); since spec R08c of Clang or of GCC
    builds = [a.build]
    wanted = ''.join(c for c in a.channels.upper() if c in CHANNELS and c not in a.skip.upper())
    if a.update and wanted != CHANNELS:
        print('--update writes whole references: no --channels/--skip')
        return 2

    if not os.path.isdir(SNAPSHOT) or not check_snapshot():
        print('SaveData snapshot %s missing or not the one of tests/headless/savedata.md5' % SNAPSHOT)
        return 2
    for sname in a.scripts:                     # the layers the scripts start from (#! savedata)
        layer = directives(os.path.join(TESTS, sname))['savedata']
        top = SNAPSHOT + '-' + layer
        if layer and (not os.path.isdir(top) or not check_snapshot(top, 'savedata-%s.md5' % layer)):
            print('SaveData layer %s (%s) missing or not the one of tests/headless/savedata-%s.md5'
                  % (top, sname, layer))
            return 2
    if not a.no_build:
        bash = shutil.which('bash') or 'bash'
        # Git's bash started from here has the Windows PATH: its own tools (dirname, cygpath: tools/toolenv.sh) first
        base = dict(os.environ, PATH=os.path.dirname(bash) + os.pathsep + os.environ.get('PATH', ''))
        # the null driver comes out of the CMake build (D30 of spec R08b)
        env = dict(base, HEADLESS='1', FAST='1')
        if a.build in ('gcc', 'linux-gcc'):
            env['GCC'] = '1'
        elif a.build == 'x87':
            env['X87'] = '1'
        elif a.build == 'linux-arm64':
            env['ARM64'] = '1'
        steps = [(['tools/build.sh'], env)]
        for cmd, env in steps:
            r = run([bash] + cmd, env)
            if r.returncode != 0:
                print('build failed: %s\n%s' % (' '.join(cmd), (r.stdout + r.stderr)[-3000:]))
                return 2
    if a.jobs > 1 and len(a.scripts) > 1 and not a.stress:
        return run_jobs(a)
    global REF
    if a.build != 'x87':
        REF = REF_SSE
    os.makedirs(REF, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='nfs4check-')
    failed = 0
    rounds = range(a.stress) if a.stress else [None]
    jobs = [(b, n, r) for r in rounds for b in builds for n in a.scripts]
    tally = {}                                  # stress mode: (script, build) -> [runs, failed]
    for build, sname, rnd in jobs:
        name = sname
        env_stress = {}
        if rnd is not None:
            seed = a.stress_seed + rnd
            env_stress = {'NFS4H_STRESS': '%d,%d' % (seed, a.stress_pct)}
            name = '%s #%d seed %d' % (name, rnd + 1, seed)
        script = os.path.join(TESTS, sname)
        d = directives(script)
        chans = ''.join(c for c in d['channels'] if c in wanted)
        if not chans and not a.update:
            print('skip %s: none of the chosen channels is checked by this script' % name)
            continue
        if rnd is not None:
            tally.setdefault((sname, build), [0, 0])[0] += 1
        tol = parse_tol(a.tol, dict(d['tol']))
        trace = os.path.join(tmp, '%s.%s%s.trace' % (sname, build, '' if rnd is None else '.r%d' % (rnd + 1)))
        ref = os.path.join(REF, os.path.splitext(sname)[0] + '.trace')
        cmd = [sys.executable, '-I', 'tools/headless_run.py', script, '--det', '--timeout', str(d['timeout']),
               '--trace', trace, '--channels', chans or '-', '--build', a.build]
        if d['ini']:
            cmd += ['--ini', d['ini']]
        if a.sandbox:
            cmd += ['--sandbox', a.sandbox]
        r = run(cmd, dict(os.environ, **dict(d['env'], **env_stress)))
        out = r.stdout + r.stderr
        m = re.search(r'exit code: (\S+)', out)
        code = m.group(1) if m else '?'
        m = re.search(r'clock: (\d+) virtual ticks, (\d+) by the fallback', out)
        ticks, fallback = (int(m.group(1)), int(m.group(2))) if m else (None, None)
        problems = []
        if code != '0':
            problems.append('exit code %s' % code)
        if fallback is None:
            problems.append('no clock summary in the log')
        elif fallback:
            problems.append('%d fallback ticks (a wait without a hook)' % fallback)
        if not os.path.exists(trace):
            problems.append('no trace')
        if 'FAIL determinism' in out:
            problems.append('aio requests that never ended (the run is not deterministic)')
        # a crash or a fatal error: the game's handler shows its abort message and the process may still end with
        # code 0 (spec A01: a crash in stream_get went through as exit code 0 with a short trace)
        m = re.search(r'MessageBox \[Abort[^\]]*\] *(.*)', out)
        if m:
            problems.append('the game aborted: %s' % m.group(1).strip()[:120])
        # the stream probe (headless.c, hl_stream_check): a stream that its own code cannot move on at a tick
        m = re.search(r'probe: stream \S+ (stalled|corrupt): (.*)', out)
        if m:
            problems.append('a stream %s: %s' % (m.group(1), m.group(2).strip()[:120]))
        def keep_output():
            """the whole output of the run (game logs, thread dump of a kill) and its trace: the sandbox is reused
            by the next run"""
            os.makedirs(FAILS, exist_ok=True)
            keep = os.path.join(FAILS, '%s.%s.%s%s.txt' % (time.strftime('%Y%m%d-%H%M%S'), sname, build,
                                                          '.stress%d' % (a.stress_seed + rnd) if rnd is not None
                                                          else ''))
            with open(keep, 'w', encoding='utf-8', newline='') as f:
                f.write(' '.join(cmd) + '\n' + ''.join('%s=%s\n' % kv for kv in env_stress.items()) + out)
            if os.path.exists(trace):
                shutil.copy2(trace, keep[:-4] + '.trace')
            print('    output of the run: %s' % os.path.relpath(keep, ROOT))

        if problems:
            failed += 1
            print('FAIL %s: %s' % (name, '; '.join(problems)))
            keep_output()
            for line in out.splitlines():
                if 'FAIL' in line or 'fallback' in line or 'exit code' in line:
                    print('    ' + line.strip())
            if code == '?':                     # the runner itself failed: its last words
                for line in out.splitlines()[-8:]:
                    print('    | ' + line.rstrip())
            if rnd is not None:
                tally[(sname, build)][1] += 1
            continue
        with open(trace, encoding='utf-8', errors='replace') as f:
            got_all = f.read().splitlines()
        got = by_channel(got_all)
        counts = ' '.join('%s %d' % (c, len(got.get(c, []))) for c in chans)
        if a.update:
            shutil.copy2(trace, ref)
            print('ref  %s: %d ticks (%s) -> %s' % (name, ticks, counts, os.path.relpath(ref, ROOT)))
            continue
        if not os.path.exists(ref):
            failed += 1
            print('FAIL %s: no reference %s (make it with --update)' % (name, os.path.relpath(ref, ROOT)))
            if rnd is not None:
                tally[(sname, build)][1] += 1
            continue
        with open(ref, encoding='utf-8', errors='replace') as f:
            want = by_channel(f.read().splitlines())
        bad = []
        for c in chans:
            first = compare(want.get(c, []), got.get(c, []), tol.get(c, 0))
            if first is not None:
                bad.append((c, first))
        if not bad:
            tols = ''.join(', tol %s=%g' % (c, tol[c]) for c in chans if tol.get(c))
            print('ok   %s: %d ticks, channels %s equal to the reference (%s%s)' % (name, ticks, chans, counts, tols))
            continue
        failed += 1
        print('FAIL %s: channel%s %s differ%s from the reference' % (
            name, 's' if len(bad) > 1 else '', ', '.join(c for c, _ in bad), '' if len(bad) > 1 else 's'))
        for c, first in bad:
            w, g = want.get(c, []), got.get(c, [])
            print('    %s (%s): from line %d of the channel (%d lines, reference %d)'
                  % (c, NAMES.get(c, '?'), first + 1, len(g), len(w)))
            show_diff(w, g, first, tol.get(c, 0))
        print('    traces: %s (this run), %s (reference)' % (trace, os.path.relpath(ref, ROOT)))
        if rnd is not None:
            tally[(sname, build)][1] += 1
            keep_output()
    if tally:
        print('stress: %d rounds, %d%% of the points perturbed, seeds %d..%d' % (
            a.stress, a.stress_pct, a.stress_seed, a.stress_seed + a.stress - 1))
        for (sname, build), (runs, bad) in sorted(tally.items(), key=lambda kv: (kv[0][1], kv[0][0])):
            print('    %-16s %-6s %3d runs, %3d failed' % (sname, build, runs, bad))
    if failed == 0:
        shutil.rmtree(tmp, ignore_errors=True)
    print('%s: %d of %d runs (%d scripts)' % ('FAILED' if failed else 'OK', len(jobs) - failed, len(jobs),
                                              len(a.scripts)))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
