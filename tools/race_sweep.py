"""Many short races in the headless mode, to find crashes, hangs and cars that end up nowhere (spec A13).

Every combination of the lists below is a race of the command line (src/runtime/quickrace.c), driven by the autopilot
with the deterministic clock and ended after --ticks simulation ticks; several run at the same time, each in a sandbox
of its own (tools/headless_run.py --sandbox). A race fails when the game does not end with code 0, shows a message
box, writes to nfs4_fault.log, hangs (the watchdog), leaves no summary, or leaves a car with a position that is not a
number or not on the track.

    python -I tools/race_sweep.py                          # the 19 tracks in both directions
    python -I tools/race_sweep.py --cars all               # and every car, on the first track of --tracks
    python -I tools/race_sweep.py --tracks Snowy,Uk --cars LDIA,PDIA --options "" "--night" "--night --weather"
    python -I tools/race_sweep.py --tracks all --options "--pursuit classic" "--split"   # Gt1 to Gt3 are left out
    python -I tools/race_sweep.py --build x87              # another build (headless_run.py --build), already built

With --cars all, the cars run on one track only; a list of cars runs on every track. The report goes to the terminal
and to build/sweep/report.txt, with the whole output of the races that failed beside it. Exit code: 0 all well, 1 a
race failed, 2 a wrong argument.
"""
import argparse
import json
import os
import queue
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from wsl import IS_LINUX, forward  # noqa: E402
OUT = os.path.join(ROOT, 'build', 'sweep')
NO_PURSUIT = {'gt1', 'gt2', 'gt3'}      # quickrace.c refuses them, as the menus do
FAR = 1e5                               # metres: no track is that big


def run(a, box, args, summary=None):
    cmd = [sys.executable, '-I', os.path.join(ROOT, 'tools', 'headless_run.py'), '--det', '--timeout', str(a.timeout),
           '--sandbox', box, '--build', a.build, '--'] + args
    if summary:
        cmd += ['--summary', summary]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1')
    return r.stdout + r.stderr


def lists(a):
    """the tracks and the cars of --list"""
    out = run(a, 'sweep1', ['--list'])
    tracks = re.findall(r'^ +\d+  (\w+)\r?$', out, re.M)
    cars = re.findall(r'^ +\d+  (\S+) +class ', out, re.M)
    if not tracks or not cars:
        sys.exit('race_sweep: the game did not list its tracks and cars:\n' + out[-2000:])
    return tracks, cars


def problems(out, path):
    """what is wrong with a race, from the output of headless_run.py and the summary"""
    bad = []
    m = re.search(r'exit code: (.*?)(?: \(|$)', out, re.M)
    code = m.group(1) if m else 'none'
    if code == '124' or 'killed' in code:
        bad.append('hang (the watchdog ended it)')
    elif code != '0':
        bad.append('exit code %s' % code)
    bad += ['message box: ' + x.strip()[:120] for x in re.findall(r'MessageBox (.*)', out)[:1]]
    if '---- nfs4_fault.log' in out:
        bad.append('fault: ' + out.split('---- nfs4_fault.log', 1)[1].strip().split('\n')[0][:160])
    bad += [x.strip()[:160] for x in re.findall(r'^nfs4: (.*)', out, re.M)[:1]]
    m = re.search(r'(\d+) by the fallback', out)
    if m and int(m.group(1)):
        bad.append('%s ticks of the clock fallback (not deterministic)' % m.group(1))
    try:
        with open(path, encoding='utf-8') as f:
            s = json.load(f)
    except (OSError, ValueError):
        return bad + ['no summary'], None
    for c in s['cars']:
        where = 'car %d (%s, %s)' % (c['id'], c['car'], c['kind'])
        if None in c['pos'] or c['speed'] is None:
            bad.append(where + ': the position or the speed is not a number')
        elif max(abs(x) for x in c['pos']) > FAR:
            bad.append(where + ': far from the track, at %s' % c['pos'])
        if not 0 <= c['node'] < s['track']['nodes']:
            bad.append(where + ': at node %d of %d' % (c['node'], s['track']['nodes']))
    return bad, s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tracks', default='all', help='names or numbers, with commas (default all)')
    ap.add_argument('--cars', default='', help='folders or numbers, with commas; all: every car, on the first track')
    ap.add_argument('--options', nargs='*', default=None, metavar='"--night ..."',
                    help='sets of options of the race, each one an argument (default: "" and "--reverse")')
    ap.add_argument('--ticks', type=int, default=1600, help='length of a race (default 1600: 17 s of driving)')
    ap.add_argument('--build', default='linux' if IS_LINUX else 'clang', help='as in headless_run.py')
    ap.add_argument('--jobs', type=int, default=max(1, min(8, (os.cpu_count() or 1) // 3)),
                    help='races at the same time (default: a third of the processors, at most 8)')
    ap.add_argument('--timeout', type=int, default=60, help='watchdog of a race, in seconds')
    # --options="--night" and the like: argparse takes a lone "--night" for an option of its own
    argv, given = [], None
    for x in sys.argv[1:]:
        if x == '--options':
            given = []
        elif given is not None and (x == '' or x.startswith('--') and x.split()[0].split('=')[0] not in
                                    ('--tracks', '--cars', '--ticks', '--build', '--jobs', '--timeout')):
            given.append(x)
        else:
            argv.append(x)
    a = ap.parse_args(argv)
    if a.build.startswith('linux') != IS_LINUX:
        if IS_LINUX:
            ap.error('--build %s is a Windows build' % a.build)
        return forward(__file__, sys.argv[1:])
    options = given if given else ['', '--reverse']
    all_tracks, all_cars = lists(a)
    tracks = all_tracks if a.tracks == 'all' else a.tracks.split(',')
    races = []
    for o in options:
        for t in tracks:
            name = all_tracks[int(t)] if t.isdigit() and int(t) < len(all_tracks) else t
            if '--pursuit' in o and name.lower() in NO_PURSUIT:
                continue
            for c in [''] if a.cars in ('', 'all') else a.cars.split(','):
                races.append(['--track', t] + (['--car', c] if c else []) + o.split())
    if a.cars == 'all':
        races += [['--track', tracks[0], '--car', c] + options[0].split() for c in all_cars]

    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    free = queue.Queue()
    for i in range(min(a.jobs, len(races))):
        free.put('sweep%d' % (i + 1))

    def one(job):
        i, race = job
        box = free.get()
        try:
            path = os.path.join(OUT, '%04d.json' % i)
            args = ['--race'] + race + ['--ticks', str(a.ticks), '--exit']
            if '--split' not in race:
                args.append('--auto')
            out = run(a, box, args, path)
        finally:
            free.put(box)
        bad, s = problems(out, path)
        if bad:
            with open(os.path.join(OUT, '%04d.txt' % i), 'w', encoding='utf-8', newline='') as f:
                f.write(' '.join(args) + '\n' + out)
        return i, race, bad, s

    t0 = time.time()
    report, failed = [], 0
    with ThreadPoolExecutor(free.qsize()) as pool:
        for i, race, bad, s in pool.map(one, enumerate(races)):
            if bad:
                failed += 1
                line = 'FAIL %04d %s: %s' % (i, ' '.join(race), '; '.join(bad))
            else:
                me = s['cars'][0]
                line = 'ok   %04d %s: node %d, place %d, top speed %.0f, %d respawns' % (
                    i, ' '.join(race), me['node'], me['place'], me['top_speed'] or 0, me['respawns'])
            print(line, flush=True)
            report.append(line)
    report.append('%s: %d of %d races (%.0f s)' % ('FAILED' if failed else 'OK', len(races) - failed, len(races),
                                                  time.time() - t0))
    print(report[-1])
    with open(os.path.join(OUT, 'report.txt'), 'w', encoding='utf-8', newline='') as f:
        f.write('\n'.join(report) + '\n')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
