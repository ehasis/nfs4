"""The tests of the debugging channel and of the MCP server (spec A14), on a headless build already built:

    python -I tools/debug/mcp_test.py [--build clang|gcc|x87] [case ...]

Every case is a game of its own, in its own sandbox; up to 6 run at the same time (one build at a time: the servers share 8 sessions). The exit code is 0 when all pass.
"""
import argparse
import base64
import json
import os
import re
import struct
import subprocess
import sys
import time
import traceback
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gamelink import ROOT, Game, GameError, GameGone, compare, windows  # noqa: E402
from gamedata import DataError  # noqa: E402

OUT = os.path.join(ROOT, 'build', 'mcp-test')
BUILD = 'clang'
RACE = ['--race', '--track', 'Snowy', '--car', 'LDIA', '--auto']
CASES = {}


def case(f):
    CASES[f.__name__] = f
    return f


def trace(name):
    return os.path.join(OUT, '%s-%s.trace' % (BUILD, name))


def read(path):
    with open(path, 'rb') as f:
        return f.read().splitlines()


def plain(name, *args, script=None):
    """a run without the channel: its output; the trace in trace(name)"""
    cmd = [sys.executable, '-I', os.path.join(ROOT, 'tools', 'headless_run.py')] + ([script] if script else [])
    r = subprocess.run(cmd + ['--det', '--build', BUILD, '--sandbox', BUILD + name, '--trace', trace(name)]
                       + (['--'] + list(args) if args else []), cwd=ROOT, capture_output=True, text=True, errors='replace')
    assert 'exit code: 0 ' in r.stdout, r.stdout[-3000:]
    return r.stdout


def game(name, args=(), *options, **more):
    return Game(args, name=BUILD + name, build=BUILD, options=['--trace', trace(name)] + list(options), **more)


def no_fallback(output):
    m = re.search(r'clock: \d+ virtual ticks, (\d+) by the fallback', output)
    assert m and m.group(1) == '0', 'ticks by the fallback: %s\n%s' % (m and m.group(1), output[-2000:])


def same_trace(a, b):
    x, y = read(trace(a)), read(trace(b))
    for i, (p, q) in enumerate(zip(x, y)):
        assert p == q, 'line %d differs:\n %r\n %r' % (i + 1, p[:300], q[:300])
    assert len(x) == len(y) > 100, 'lengths %d and %d' % (len(x), len(y))


@case
def stop():
    """stops of 10 s (more than the fallback of the clock) and of all kinds do not change the run"""
    args = RACE + ['--ticks', '1500', '--exit']
    plain('mtstop1', *args)
    g = game('mtstop2', args, '--timeout', '9', slow=1)     # the watchdog would end it during the stop
    s = g.run(300)
    assert (s['why'], s['where'], s['sim']) == ('tick', 'sim', 300), s
    time.sleep(10)
    assert g.state()['sim'] == 300
    s = g.run(1)
    assert s['sim'] == 301, s
    c = s['clock']
    s = g.run(7, 'clock')
    assert (s['clock'], s['where'], s['why']) == (c + 7, 'clock', 'tick'), s
    n = s['sim']
    s = g.run(5)
    assert s['sim'] == n + 5, (n, s)
    try:
        g.command('nonsense')
        raise AssertionError('a bad command was taken')
    except GameError:
        pass
    try:
        g.run(100000)
        raise AssertionError('the race did not end')
    except GameGone as e:
        assert 'exit code: 0 ' in e.output, e.output[-2000:]
        no_fallback(e.output)
    same_trace('mtstop1', 'mtstop2')


@case
def leave():
    """the limit of a run, and the game that ends when its client goes away"""
    g = game('mtleave')
    s = g.run(10, max_clock=50)                     # in the menus: no simulation
    assert s['why'] == 'limit' and s['sim'] == 0, s
    g.sock.close()
    g.sock = None
    t = time.time()
    g.close()
    assert time.time() - t < 10 and 'the client went away' in g.output, g.output[-2000:]


@case
def script():
    """race_quick.txt line by line gives the trace of the script; a wrong command leaves the game alive"""
    path = os.path.join(ROOT, 'tests', 'headless', 'race_quick.txt')
    plain('mtscript1', script=path)
    with open(path, encoding='utf-8') as f:
        lines = [x.strip() for x in f if x.strip() and not x.startswith('#')]
    with game('mtscript2') as g:
        try:
            for x in lines:
                g.script(x)
            g.run(100000, 'clock')
        except GameGone as e:
            assert 'exit code: 0 ' in e.output, e.output[-2000:]
            no_fallback(e.output)
    same_trace('mtscript1', 'mtscript2')
    with game('mtscript3') as g:
        g.script('waitmenu setup')
        for wrong in ('click nothing_like_this', 'answer 0', 'waitmenu nowhere 500', 'nonsense'):
            try:
                g.script(wrong)
                raise AssertionError('taken: ' + wrong)
            except GameError as e:
                assert str(e), wrong
        assert g.menu()['screen'].lower() == 'setup', g.menu()
        g.script('key down')
        g.quit()
        assert 'exit code: 0 ' in g.output, g.output[-2000:]


def f32(x):
    """the 32-bit float that a value with its 9 digits is"""
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fails(f, *args):
    try:
        r = f(*args)
    except (GameError, DataError) as e:
        return str(e)
    raise AssertionError('%s was taken: %r' % (args, r))


@case
def data():
    """the data by name: the cars as in channel C of the trace; pointers, structs, old names; writing"""
    seen = []
    summary = os.path.join(OUT, BUILD + '-data.json')
    g = game('mtdata', RACE + ['--laps', '2', '--ticks', '1200', '--summary', summary, '--exit'])
    s = g.run(900)
    while len(seen) < 3:
        before = s['sim'] // 16
        s = g.run(1, 'clock')
        if s['sim'] // 16 != before:                # channel C writes its line right after this stop
            cars = []
            for i in range(g.read('g_all_car_count')):
                c = 'g_car_ptrs_all[%d]' % i
                v = [g.read(c + x) for x in ('->car_id', '->lap', '.track_pos.node', '->place', '->race_state',
                                             '->speed_xz')] + g.read(c + '->pos')
                cars.append('%d %d %d %d %d %.6f %.6f %.6f %.6f' % tuple(
                    f32(x) if isinstance(x, float) else x for x in v))
            seen.append(('C %d ' % s['clock'], 'sim %d n %d | %s' % (s['sim'], len(cars), ' | '.join(cars))))
    assert g.read('DAT_007c4ce4') == g.read('g_track') == 6                 # an old name
    assert g.read('g_cars[0]->pos') == g.read('g_car_ptrs_all[0].pos')
    car = g.read('g_cars[0]')
    assert car['pos'] == g.read('g_cars[0].pos') and car['track_pos']['node'] == g.read('g_cars[0].track_pos.node')
    perf = g.read('g_car_ptrs_all[0]->perf', 1)
    assert perf.startswith('0x') and len(g.read(perf.split()[0] + ' as CarPerf')) > 20, perf
    assert len(g.read('g_racer_setups')) == 16 and isinstance(g.read('g_racer_setups[0].name'), str)
    assert g.read('g_cars[0].pos[0] as uint') > 0
    assert 1 <= g.read('g_cam_active[0][0] as int[90]')[0] <= 0x11          # the mode of the camera
    assert 'g_lap_count' in fails(g.read, 'g_lap_cout')
    assert 'pos' in fails(g.read, 'g_cars[0].poss')
    for wrong in ('g_cars[16].pos', 'g_track->x', 'g_cars[0', '0x10 as int', 'g_track as Nothing'):
        fails(g.read, wrong)
    for expr, v in (('g_track', 'x'), ('g_track', 1.5), ('g_cars[0].pos', [1, 2]), ('g_cars[0]', 1),
                    ('g_cars[0].active', 300)):
        fails(g.write, expr, v)
    fails(g.poke, g.data.at['hl_sim_tick'], b'x')                           # not in the code
    g.run(1, 'clock')                                   # the trace writes the line of the last stop first
    g.write('g_lap_count', 5)
    pos = g.read('g_cars[0].pos')
    g.write('g_cars[0].pos', [pos[0], pos[1] + 100, pos[2]])                # up in the air: it falls
    g.run(1)
    assert pos[1] + 90 < g.read('g_cars[0].pos[1]') < pos[1] + 101
    try:
        g.run(5000)
    except GameGone as e:
        assert 'exit code: 0 ' in e.output, e.output[-2000:]
    lines = {tuple(x.decode().split()[:2]): x.decode() for x in read(trace('mtdata')) if x.startswith(b'C ')}
    for key, want in seen:
        line = lines[tuple(key.split())]
        assert line.split(' ', 3)[3] == want, (line, want)
    with open(summary, encoding='utf-8') as f:
        assert json.load(f)['race']['laps'] == 5


@case
def until():
    """a run that stops by a condition does it at the very tick, as stepping one by one finds it"""
    fast, lap = 'g_cars[0].speed_xz > 40', 'g_cars[0].lap changed'
    with game('mtuntil1', RACE + ['--node', '900']) as g:
        g.run(1)
        start = g.read('g_cars[0].lap')
        first = {}
        while len(first) < 2:
            s = g.run(1)
            assert s['sim'] < 5000, first
            if g.read('g_cars[0].speed_xz') > 40:
                first.setdefault(fast, s['sim'])
            if g.read('g_cars[0].lap') != start:
                first.setdefault(lap, s['sim'])
    with game('mtuntil2', RACE + ['--node', '900']) as g:
        g.run(1)
        for c in sorted(first, key=first.get):
            s = g.run(5000, until=[c])
            assert (s['why'], s['where'], s['sim']) == ('condition', 'sim', first[c]), (c, s, first)
        n = s['sim']
        s = g.run(100, until=['g_cars[0].speed_xz > 40', 'g_track != 6'])   # one of two: not enough
        assert (s['why'], s['sim']) == ('tick', n + 100), s
        s = g.run(100, until=['g_track == 6'])                              # already true: after one tick
        assert (s['why'], s['sim']) == ('condition', n + 101), s
        s = g.run(500, 'clock', until=['g_ticks changed'])
        assert (s['why'], s['where']) == ('condition', 'clock'), s
        for wrong in ('g_cars[0].pos > 1', 'g_track = 6', 'g_track > x', 'g_nothing changed'):
            fails(g.run, 10, 'sim', None, [wrong])
        fails(g.run, 10, 'sim', None, ['g_track == 6'] * 9)
    return 'speed at tick %d, lap at %d' % (first[fast], first[lap])


class Client:
    """the MCP server as its client sees it"""

    def __init__(self):
        self.p = subprocess.Popen([sys.executable, '-I', os.path.join(HERE, 'mcp_server.py')], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE)
        self.n = 0

    def ask(self, method, **params):
        self.n += 1
        m = {'jsonrpc': '2.0', 'id': self.n, 'method': method, 'params': params}
        self.p.stdin.write(json.dumps(m).encode() + b'\n')
        self.p.stdin.flush()
        r = json.loads(self.p.stdout.readline())
        assert r['id'] == self.n and r['jsonrpc'] == '2.0', r
        return r

    def content(self, name, bad=False, /, **args):
        r = self.ask('tools/call', name=name, arguments=args)['result']
        assert bool(r.get('isError')) == bad, r
        return r['content']

    def text(self, name, bad=False, /, **args):
        return self.content(name, bad, **args)[0]['text']

    def json(self, name, /, **args):
        return json.loads(self.text(name, **args))

    def close(self):
        self.p.stdin.close()
        assert self.p.wait(30) == 0


def alive(pid):
    r = subprocess.run(['tasklist', '/FI', 'PID eq %d' % pid, '/NH'], capture_output=True, text=True, errors='replace')
    return 'nfs4_sdl' in r.stdout


def game_pid(c, name='main'):
    """of the game of a session, from the file it wrote in its sandbox"""
    log = c.text('log', session=name, pattern='debug: listening on port')
    port = log.split()[-1]
    for i in range(1, 9):
        path = os.path.join(ROOT, 'build', 'game-sandbox-mcp%d' % i, 'nfs4_debug.txt')
        if os.path.exists(path):
            with open(path, encoding='ascii') as f:
                w = f.read().split()
            if w[0] == port:
                return int(w[2])
    raise AssertionError('no game on port ' + port)


@case
def server():
    """a whole session through the MCP server, with the mistakes a client can make"""
    c = Client()
    r = c.ask('initialize', protocolVersion='2025-06-18', capabilities={}, clientInfo={'name': 'test', 'version': '0'})
    assert r['result']['protocolVersion'] == '2025-06-18' and 'tools' in r['result']['capabilities'], r
    c.p.stdin.write(b'{"jsonrpc":"2.0","method":"notifications/initialized"}\n')
    tools = {t['name']: t for t in c.ask('tools/list')['result']['tools']}
    assert set(tools) >= {'start', 'stop', 'sessions', 'run', 'read', 'write', 'find', 'cars', 'command', 'log'}, tools
    assert c.ask('ping')['result'] == {}
    assert c.ask('nothing')['error']['code'] == -32601
    assert c.ask('tools/call', name='nothing')['error']['code'] == -32601
    assert 'no session' in c.text('run', True, ticks=5)
    assert 'Snowy' in c.text('start', build=BUILD, args='--list')
    assert 'Nowhere' in c.text('start', True, build=BUILD, args='--race --track Nowhere')
    assert 'NOCAR' in c.text('start', True, build=BUILD, args='--race --car NOCAR')
    s = c.json('start', build=BUILD, args=' '.join(RACE))
    assert (s['sim'], s['where']) == (0, 'sim'), s
    for wrong in ({}, {'ticks': 'x'}, {'ticks': 0}, {'ticks': 5, 'what': 1}, {'ticks': 5, 'unit': 'day'},
                  {'ticks': 5, 'until': ['nonsense']}):
        c.text('run', True, **wrong)
    s = c.json('run', ticks=700)
    assert s['sim'] == 700 and s['why'] == 'tick', s
    cars = c.json('cars')
    assert len(cars) == 8 and cars[0]['speed'] > 1, cars
    r = c.json('read', names=['g_cars[0].pos', 'g_nothing'])
    assert r['g_cars[0].pos']['value'] == cars[0]['pos'] and 'error' in r['g_nothing'], r
    assert c.json('write', name='g_lap_count', value=7) == {'before': 2, 'now': 7}
    assert 'g_lap_count' in c.text('find', text='lap_count')
    assert c.json('sessions')[0]['writes'] == [{'tick': 700, 'name': 'g_lap_count', 'value': 7}]
    assert c.json('rewind', tick=650)['sim'] == 650 and c.json('sessions')[0]['writes'] == []
    c.json('command', line='seed 5')
    assert c.json('read', names=['g_rand_seed as int'])['g_rand_seed as int']['value'] == 5
    assert 'not found' in c.text('command', True, line='click nothing_here')
    b = c.json('start', build=BUILD, session='two')         # the menus, beside the race
    assert b['menu']['screen'], b
    assert [x['session'] for x in c.json('sessions')] == ['main', 'two']
    pids = [game_pid(c), game_pid(c, 'two')]
    assert all(map(alive, pids)), pids
    assert 'exit code: 0 ' in c.text('stop', session='two')
    c.close()                                               # with a session open
    time.sleep(1)
    assert not any(map(alive, pids)), pids


@case
def crash():
    """a game that crashes: the answer has the function of the fault; another session can start after it"""
    c = Client()
    c.json('start', build=BUILD, args=' '.join(RACE))
    c.json('run', ticks=600)
    c.json('write', name='g_car_ptrs_all[1]', value=16)
    text = c.text('run', True, ticks=100)
    assert 'nfs4_fault.log' in text and re.search(r'<\w+\+[0-9a-f]+>', text), text
    assert 'no session' in c.text('cars', True)
    assert 'exit code' in c.text('log', which='all', lines=1000)
    c.json('start', build=BUILD)
    c.p.kill()                                              # the server dies: its game goes with it
    c.p.wait()
    return text.split('nfs4_fault.log:')[1].strip().splitlines()[0][:150]


@case
def screen():
    """the frame of a stop: the same in two runs, of the race and of the menus"""
    c = Client()
    if BUILD == 'x87':
        assert 'x87' in c.text('start', True, build=BUILD, video=True)
        c.json('start', build=BUILD)
        assert 'x87' in c.text('screenshot', True)
        c.close()
        return 'no video driver'
    shots = {}
    for args, ticks in ((' '.join(RACE), 700), ('', 200)):
        for n in ('one', 'two'):
            c.json('start', session=n, build=BUILD, args=args)
            c.json('run', session=n, ticks=ticks, unit='sim' if args else 'clock')
            r = c.content('screenshot', session=n)[0]
            assert r['type'] == 'image' and r['mimeType'] == 'image/png', r
            shots[args, n] = base64.b64decode(r['data'])
            assert shots[args, n].startswith(b'\x89PNG') and len(shots[args, n]) > 20000, len(shots[args, n])
        assert shots[args, 'one'] == shots[args, 'two']
        with open(os.path.join(OUT, '%s-%s.png' % (BUILD, 'race' if args else 'menu')), 'wb') as f:
            f.write(shots[args, 'one'])
    c.json('start', build=BUILD, video=False)
    assert 'no video driver' in c.text('screenshot', True)
    c.close()


@case
def screen_trace():
    """taking the screen changes nothing of the race"""
    if BUILD == 'x87':
        return 'no video driver'
    shots = {}

    def one(take):
        g = game('mtscreen%d' % take, RACE + ['--ticks', '900', '--exit'], '--driver', 'builtin')
        g.run(601)
        for _ in range(8):
            g.run(3, 'clock')
            if take:
                g.screenshot()
        shots[take] = g.screenshot()
        try:
            g.run(5000)
        except GameGone as e:
            no_fallback(e.output)
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(one, (False, True)))
    assert shots[False] == shots[True]
    same_trace('mtscreen0', 'mtscreen1')


def same_state(g, a, b, what):
    d = g.data.differences('all', a, b)
    assert not d, '%s: %d differences\n%s' % (what, len(d), '\n'.join('%s (%s): %r, %r' % (r.text, r.type(), x, y)
                                                                      for r, x, y in d[:60]))


@case
def rewind():
    """from tick 1500 to 700 and to 1500 again, with a write and a command on the way: the same state"""
    with game('mtrewind', RACE + ['--laps', '2']) as g:
        g.load_race()
        g.run(300)
        g.run(20, 'clock')
        g.script('seed 99')
        g.run(700 - g.last['sim'])
        early = g.snapshot()
        g.run(300)
        g.write('g_cars[0].vel', [0.0, 5.0, 0.0])
        g.script('holdsim left 30')
        g.run(1500 - g.last['sim'])
        late = g.snapshot()
        fails(g.rewind, 5000)
        assert 'holdsim' in fails(g.rewind, 1010) and g.last['sim'] == 1500     # inside a command: nothing is lost
        fails(g.script, 'waitmenu nowhere 500')
        moved = g.last['sim']                   # a command that failed took its time too
        g.rewind(1500)
        s = g.rewind(moved)
        assert s['sim'] == moved and 0 <= s['clock'] - g.journal[-1][1]['clock'] <= 2, (s, g.journal[-1])
        g.rewind(1500)
        for tick, want in ((700, early), (1500, late), (700, early)):
            s = g.rewind(tick)
            assert (s['sim'], s['where']) == (tick, 'sim'), s
            same_state(g, want, g.snapshot(), 'tick %d' % tick)
        g.run(800)                              # without the write: another race
        assert any(r.text.startswith('g_cars[0].pos') for r, _, _ in g.data.differences('all', late, g.snapshot()))
        fails(g.rewind, 1501)


@case
def rewind_menus():
    """to tick 0 of a race that was started in the menus; a pointer written stops a rewind over it"""
    with open(os.path.join(ROOT, 'tests', 'headless', 'race_quick.txt'), encoding='utf-8') as f:
        lines = [x.strip() for x in f if x.strip() and not x.startswith('#')]
    with game('mtrewind2') as g:
        for x in lines[:lines.index('waitrace')]:
            g.script(x)
        g.run(200)
        late = g.snapshot('cars')
        s = g.rewind(0)
        assert (s['sim'], s['where']) == (0, 'sim') and g.read('g_all_car_count') > 1, s
        g.rewind(200)
        assert not g.data.differences('cars', late, g.snapshot('cars'))
        g.write('g_car_ptrs_all[1]', g.read('g_car_ptrs_all[1]').split()[0])       # an address of the executable
        g.run(10)
        g.rewind(205)
        perf = g.read('g_track_nodes').split()[0]                                  # one of the heap
        g.write('g_track_nodes', perf)
        g.run(10)
        assert 'address' in fails(g.rewind, 210)
        assert g.last['sim'] == 215


@case
def ended():
    """a game that ended by itself is told by sessions, and the others stay"""
    c = Client()
    for n in ('main', 'two'):
        c.json('start', session=n, build=BUILD, video=False)
    pid = game_pid(c, 'two')
    subprocess.run(['taskkill', '/F', '/PID', str(pid)], capture_output=True)
    r = c.json('sessions')
    assert [(x['session'], 'ended' in x) for x in r] == [('main', False), ('two', True)], r
    assert [x['session'] for x in c.json('sessions')] == ['main']
    c.json('run', ticks=5, unit='clock')
    c.close()


@case
def compare_same():
    """two equal runs are equal in all the data, in a race with everything on"""
    args = ['--race', '--track', 'Uk', '--pursuit', 'classic', '--night', '--auto']
    with ThreadPoolExecutor(2) as pool:
        a, b = pool.map(lambda n: Game(args, name=BUILD + n, build=BUILD), ('mtsame1', 'mtsame2'))
        list(pool.map(Game.load_race, (a, b)))
    with a, b:
        tick, d = compare(a, b, 3000, 'all')
        assert tick is None and a.last['sim'] == b.last['sim'] == 3000, (tick, [x[0].text for x in d[:20]])


@case
def compare_change():
    """a key more in one of two equal runs, and a value changed by hand: found at the right tick, with the right name"""
    found = []
    args = ['--race', '--track', 'Snowy', '--car', 'LDIA']
    for n, tolerance in enumerate((0, 1e-30)):              # by the hashes; reading the cars at every tick
        a, b = [game('mtchange%d%d' % (n, i), args) for i in (1, 2)]
        with a, b:
            for g in (a, b):
                g.run(600)
                g.script('down up')
                g.run(300)
            b.script('down left')
            tick, d = compare(a, b, 400, tolerance=tolerance)
            assert tick and tick > 900 and d[0][0].text == 'g_cars[0].pos[0]', (tick, d[:5])
            found.append((tick, [(x[0].text, x[1], x[2]) for x in d]))
            if n == 0:
                assert a.last['sim'] == b.last['sim'] == tick
                a.write('g_lap_count', 6)
                assert 'g_lap_count' in [x[0].text for x in compare(a, b, 1, 'all')[1]]
                fails(compare, a, b, 1, 'all', 0.1)
                fails(compare, a, b, 1, 'cars', 0, ['nothing'])
                a.run(1)
                fails(compare, a, b, 1)                     # not at the same tick
    assert found[0] == found[1], found
    return 'tick %d: %s' % (found[0][0], ', '.join(x[0] for x in found[0][1][:3]))


@case
def compare_builds():
    """Clang and x87: the floats part at the last digits, the positions stay together for a while"""
    if BUILD != 'x87':
        return 'only with --build x87'
    c = Client()
    for n, build in (('clang', 'clang'), ('x87', 'x87')):
        c.json('start', session=n, build=build, args=' '.join(RACE), video=False)
    exact = c.text('compare', a='clang', b='x87', ticks=2000)
    for n in ('clang', 'x87'):
        c.json('rewind', session=n, tick=0)
    near = c.text('compare', a='clang', b='x87', ticks=2000, tolerance=0.05, fields=['pos'])
    c.close()
    t = [int(re.match(r'first difference before tick (\d+)', x).group(1)) for x in (exact, near)]
    assert t[0] < t[1], (exact, near)
    return 'exact to tick %d, positions within 0.05 to tick %d' % tuple(t)


def window():
    """a session in the window (only when asked for by name: it opens the game on the screen)"""
    c = Client()
    s = c.json('start', build=BUILD, window=True, args=' '.join(RACE))
    assert (s['sim'], s['where']) == (0, 'sim'), s
    s = c.json('run', ticks=700)
    assert (s['sim'], s['why']) == (700, 'tick'), s
    before = c.json('read', names=['g_cars[0].pos', 'g_ticks', 'g_tick_b0', 'g_net_time'])
    time.sleep(30)                                      # longer than hang_watch.py lets a process be idle
    assert c.json('read', names=['g_cars[0].pos', 'g_ticks', 'g_tick_b0', 'g_net_time']) == before
    clock = s['clock']
    for i in range(1, 11):                              # goes on from there, without catching up
        s = c.json('run', ticks=1)
        assert s['sim'] == 700 + i, s
    s = c.json('run', ticks=128)
    assert s['clock'] - clock < 138 * 2 + 60, (clock, s)
    assert c.content('screenshot')[0]['type'] == 'image'
    c.text('resume', until=['g_cars[0].speed_xz > 40'])
    assert 'running' in c.text('read', True, names=['g_track'])
    s = c.json('wait', seconds=60)
    assert s['why'] == 'condition' and c.json('read', names=['g_cars[0].speed_xz'])[
        'g_cars[0].speed_xz']['value'] > 40, s
    c.text('resume')
    assert c.json('wait', seconds=2)['why'] == 'running'
    s = c.json('pause')
    assert s['why'] == 'interrupted', s
    assert 'window' in c.text('rewind', True, tick=1)
    c.json('command', line='key esc')                   # the pause menu of the game
    s = c.json('run', ticks=64, unit='clock')
    assert s['why'] == 'tick', s
    pid = game_pid(c)
    c.close()                                           # the server ends: the game goes on
    time.sleep(3)
    assert alive(pid)
    c = Client()                                        # another one takes it
    assert c.json('attach')['where'] != 'running' and game_pid(c) == pid
    folder = [f for f in windows() if Game._where(f)[2] == pid][0]
    assert os.path.exists(os.path.join(folder, 'nfs4_debug_hold.txt'))
    t = time.time()
    assert 'another client' in c.text('attach', True, session='b') and time.time() - t < 30
    c.json('start', session='c', build=BUILD, video=False)      # not in the sandbox of the game in the window
    assert game_pid(c, 'c') != pid and alive(pid)
    c.json('start', build=BUILD, video=False)           # in the place of the one in the window, which ends
    time.sleep(1)
    assert not alive(pid) and not os.path.exists(os.path.join(folder, 'nfs4_debug_hold.txt'))
    c.close()


def main():
    global BUILD
    ap = argparse.ArgumentParser()
    ap.add_argument('cases', nargs='*', metavar='case', help='default all: ' + ', '.join(CASES)
                    + '; window, which opens the game on the screen, only by name')
    ap.add_argument('--build', default='clang', choices=['clang', 'gcc', 'x87'])
    a = ap.parse_args()
    BUILD = a.build
    os.makedirs(OUT, exist_ok=True)

    def one(name):
        t = time.time()
        try:
            r = (window if name == 'window' else CASES[name])()
            return name, True, '%.1f s%s' % (time.time() - t, '; ' + r if r else '')
        except Exception:
            return name, False, traceback.format_exc()
    bad = 0
    with ThreadPoolExecutor(6) as pool:
        for name, ok, text in pool.map(one, a.cases or CASES):
            print('%s %s: %s' % ('ok  ' if ok else 'FAIL', name, text), flush=True)
            bad += not ok
    print('%s: %s build' % ('FAILED (%d)' % bad if bad else 'OK', BUILD))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
