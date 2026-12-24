"""The client side of the debugging channel of the headless build (spec A14; src/headless/hl_debug.c has the commands).

    with Game(['--race', '--track', 'Snowy', '--auto'], name='dbg1') as g:
        g.run(300)                      # 300 simulation ticks
        print(g.state())

A Game starts tools/headless_run.py --debug, in a sandbox of its own (build/game-sandbox-<name>), and talks to the game
by TCP on this machine. The game is always stopped between two calls, but for a game in its window (window=True, or
Game.attach to one started by hand with headless_run.py --debug --window) after resume(). Used by
tools/debug/mcp_server.py and by tools/debug/mcp_test.py. On Windows only, for the builds of Windows.
"""
import ctypes
import glob
import math
import os
import re
import secrets
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gamedata import Data  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SANDBOX = os.path.join(ROOT, 'build', 'game-sandbox')
DEBUG_FILE = 'nfs4_debug.txt'
DEBUG_EXE = 'nfs4_debug_exe.txt'
MAX_CLOCK = 128 * 180                   # the default limit of a run: 3 minutes of the game's clock


class GameError(Exception):
    """the game refused a command (it goes on, stopped)"""


class GameGone(Exception):
    """the game ended; .output is what headless_run.py printed: the exit code and the logs"""

    def __init__(self, what, output=''):
        super().__init__(what)
        self.output = output


def running(folder):
    """the pid of the game with --debug that runs in that sandbox, or None"""
    found = Game._where(folder)
    if found is None or sys.platform != 'win32':
        return None
    k = ctypes.WinDLL('kernel32')
    k.OpenProcess.restype = ctypes.c_void_p
    ph = k.OpenProcess(0x1000 | 0x00100000, False, found[2])        # query limited, synchronize
    if not ph:
        return None
    try:                                                            # the number may be another process's by now
        buf, n = ctypes.create_unicode_buffer(32768), ctypes.c_ulong(32768)
        same = k.QueryFullProcessImageNameW(ctypes.c_void_p(ph), 0, buf, ctypes.byref(n)) \
            and os.path.normcase(os.path.dirname(buf.value)) == os.path.normcase(folder)
        return found[2] if same and k.WaitForSingleObject(ctypes.c_void_p(ph), 0) == 0x102 else None
    finally:
        k.CloseHandle(ctypes.c_void_p(ph))


def windows():
    """the sandboxes where a game in its window, that can be attached to, runs"""
    out = []
    for folder in sorted(glob.glob(SANDBOX + '*')):
        try:
            with open(os.path.join(folder, DEBUG_EXE), encoding='utf-8') as f:
                window = f.read().split('\n')[1] == 'window'
        except (OSError, IndexError):
            continue
        if window and running(folder):
            out.append(folder)
    return out


class Game:
    def __init__(self, args=(), name='debug', build='clang', exe=None, options=(), start_timeout=60,
                 window=False, slow=8):
        """args: of the game (quickrace.c); options: of headless_run.py; window: visible, played by a person, who must have
        agreed to it; slow: how many times longer the limits of the headless in real time are (NFS4H_SLOW): a slow start on
        a busy machine must not make the clock tick by itself, which would make the run another one"""
        self.name, self.args, self.build = name, list(args), build
        self.options, self.start_timeout = list(options) + (['--window'] if window else []), start_timeout
        self.window, self.slow = window, slow
        self.dir = SANDBOX + '-' + name
        exe = os.path.abspath(exe) if exe else os.path.join(
            ROOT, 'build', ('' if build == 'clang' else build + '-') + 'headless-sdl', 'nfs4_sdl.exe')
        # a copy, for rewind: the build may be made again while the session is open
        self.exe = os.path.join(self.dir, 'exe', 'nfs4_sdl.exe')
        os.makedirs(os.path.dirname(self.exe), exist_ok=True)
        try:
            for name in ('nfs4_sdl.exe', 'linked.map', 'SDL3.dll'):
                shutil.copy2(exe if name.endswith('.exe') else os.path.join(os.path.dirname(exe), name),
                             os.path.join(os.path.dirname(self.exe), name))
        except FileNotFoundError as e:
            raise GameError('%s: not there; build it first (HEADLESS=1 bash tools/build.sh)' % e.filename) from None
        self._data = None
        # what was done, for rewind: ('stop', state), ('script', state before, line), ('write', state, name, value,
        # whether it only means something in this run)
        self.journal, self.done = [], 0         # done: how many of them the game has behind it
        self._launch()

    def _launch(self):
        self.sock, self.buf, self.output = None, b'', None
        self.log = tempfile.TemporaryFile()
        token = secrets.token_hex(16)
        where = os.path.join(self.dir, DEBUG_FILE)
        if os.path.exists(where):
            os.remove(where)                # of a session before: headless_run.py removes it too, but later
        cmd = [sys.executable, '-I', os.path.join(ROOT, 'tools', 'headless_run.py'), '--debug', '--sandbox', self.name,
               '--build', self.build, '--exe', self.exe] + self.options
        self.proc = subprocess.Popen(cmd + (['--'] + self.args if self.args else []), cwd=ROOT, stdin=subprocess.DEVNULL,
                                     stdout=self.log, stderr=self.log,
                                     env=dict({'NFS4H_SLOW': str(self.slow)}, **os.environ, NFS4H_DEBUG_TOKEN=token))
        end = time.time() + self.start_timeout
        while True:
            found = self._where(self.dir)
            if found and found[1] == token:
                break
            if self.proc.poll() is not None:
                raise self._gone('the game did not start')
            if time.time() > end:
                self.close()
                raise GameGone('the game did not start in %d s' % self.start_timeout, self.output)
            time.sleep(0.02)
        self._connect(*found)

    @staticmethod
    def _where(folder):
        """(port, token, pid) that the game of that folder wrote, or None"""
        try:
            with open(os.path.join(folder, DEBUG_FILE), encoding='ascii') as f:
                line = f.read()
        except OSError:
            return None
        if not line.endswith('\n'):
            return None
        port, token, pid = line.split()
        return int(port), token, int(pid)

    @classmethod
    def attach(cls, folder=SANDBOX):
        """a game in its window without a client (windows()), as one started by hand; it stops"""
        g = cls.__new__(cls)
        found = cls._where(folder)
        if found is None:
            raise GameGone('no game with --debug --window ran in %s' % folder)
        with open(os.path.join(folder, DEBUG_EXE), encoding='utf-8') as f:
            g.exe = f.read().split('\n')[0]
        g.name, g.dir, g.args, g.window, g._data = os.path.basename(folder), folder, [], True, None
        g.build = 'gcc' if 'gcc-' in os.path.basename(os.path.dirname(g.exe)) else 'clang'
        g.journal, g.done, g.proc, g.log = [], 0, None, None
        g.sock, g.buf, g.output = None, b'', None
        try:
            g._connect(*found)
        except (OSError, GameGone):
            raise GameGone('the game of %s is not running, or has another client' % folder) from None
        return g

    def _connect(self, port, token, pid):
        self.port, self.pid = port, pid
        self.sock = socket.create_connection(('127.0.0.1', self.port), timeout=20)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.command('auth ' + token)       # with the time limit: a game that has a client does not answer
        self.sock.settimeout(None)
        self.last = self.state()

    # ---- the line protocol ----
    def command(self, line):
        """one command, its answer without the 'ok'; GameError for an 'err', GameGone when the game ended"""
        if self.sock is None:
            raise GameGone('the game ended', self.output or '')
        try:
            self.sock.sendall(line.encode('latin-1') + b'\n')
            while b'\n' not in self.buf:
                part = self.sock.recv(1 << 18)
                if not part:
                    raise ConnectionError('closed')
                self.buf += part
        except OSError:
            raise self._gone('the game ended during: ' + line[:80]) from None
        answer, self.buf = self.buf.split(b'\n', 1)
        answer = answer.decode('latin-1')
        if answer.startswith('ok'):
            return answer[3:]
        raise GameError(answer[4:])

    def _gone(self, what):
        self.close()
        return GameGone(what, self.output)

    def close(self):
        """ends the game, whatever it is doing, and keeps its logs in .output; a game in its window goes on alone"""
        if self.sock is not None:
            self.sock.close()               # the game ends by itself when its client goes away
            self.sock = None
        if self.output is not None:
            return
        if self.window:
            try:
                self.proc.wait(3)               # it ended by itself?
            except (AttributeError, subprocess.TimeoutExpired):
                self.output = self._logs()
                return
        try:
            self.proc.wait(timeout=20)
        except subprocess.TimeoutExpired:
            if sys.platform == 'win32':     # headless_run.py and the game it started, nothing else
                subprocess.run(['taskkill', '/T', '/F', '/PID', str(self.proc.pid)], capture_output=True)
            else:
                self.proc.kill()
            self.proc.wait()
        self.log.seek(0)
        self.output = self.log.read().decode('utf-8', 'replace')
        self.log.close()

    def _logs(self):
        """of a game that is not ours to wait for, as headless_run.py prints them"""
        out = ''
        for name in ('nfs4_headless.log', 'nfs4_sdl.log', 'nfs4_fault.log'):
            try:
                with open(os.path.join(self.dir, name), encoding='latin-1') as f:
                    out += '---- %s\n%s\n' % (name, f.read())
            except OSError:
                pass
        return out

    def quit(self):
        """ends the game with code 0"""
        try:
            self.command('quit')
        except GameGone:
            pass
        self.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    # ---- what the game does ----
    @staticmethod
    def _state(answer):
        w = answer.split()
        d = dict(zip(w[::2], w[1::2]))
        return {k: int(v) if v.lstrip('-').isdigit() else v for k, v in d.items()}

    def state(self):
        return self._state(self.command('state'))

    def run(self, ticks, kind='sim', max_clock=None, until=()):
        """goes on for so many ticks of the simulation (kind 'sim') or of the clock ('clock'), or until all the
        conditions hold ('g_cars[0].speed_xz > 60', 'g_cars[0].lap changed'); the state, with why: condition, tick (it
        ran them all), limit (max_clock ticks of the clock) or interrupted"""
        self.command('until')
        for c in until:
            self.command('until ' + self.data.condition(self.memory, c))
        return self._note('stop', self._go(kind, ticks, max_clock))

    # ---- a game in its window ----
    def _window(self):
        if not self.window:
            raise GameError('only for a game in its window: here the game is stopped between two calls')

    def resume(self, until=()):
        """lets the player play, until pause() or until all the conditions hold; does not wait"""
        self._window()
        self.command('until')
        for c in until:
            self.command('until ' + self.data.condition(self.memory, c))
        self.command('go')

    def wait(self, seconds):
        """after resume: waits for its conditions, at most so long; the state, with why running if they did not hold"""
        self._window()
        return self._stopped('wait %d' % (seconds * 1000))

    def pause(self):
        """stops the game"""
        self._window()
        return self._stopped('pause')

    def _stopped(self, command):
        s = self._state(self.command(command))
        if s['where'] != 'running':
            self.last = s
        return s

    def _go(self, kind, ticks, max_clock=None):
        if max_clock is None:
            max_clock = ticks * 4 + MAX_CLOCK
        self.last = self._state(self.command('run %s %d %d' % (kind, ticks, max_clock)))
        return self.last

    def _note(self, kind, state, *what):
        del self.journal[self.done:]            # something else is done after a rewind: what came after is gone
        self.journal.append((kind, state) + what)
        self.done += 1
        return state

    def load_race(self):
        """goes on until the first simulation tick is about to run: the race of the arguments is loaded, or the game
        has told what is wrong with them (GameGone)"""
        return self.run(0, max_clock=MAX_CLOCK)

    def load_menus(self):
        """goes on until the first screen of the menus is there"""
        return self.run(MAX_CLOCK, 'clock', until=['g_menu_current_screen != 0'])

    def script(self, line):
        """a command of the headless scripts (click, key, waitmenu, holdsim, seed...); GameError when it fails"""
        before, error = self.last, None
        try:
            self.last = self._state(self.command('script ' + line))
        except GameError as e:
            self.last, error = self.state(), e  # the clock may have gone on
        self._note('script', before, line)
        self._note('stop', self.last)
        if error:
            raise error
        return self.last

    # ---- going back ----
    def rewind(self, tick):
        """takes the race to that simulation tick, before anything that was done there: starts the game again and does
        what was done until then, at the same ticks (the deterministic clock gives the same run). What was done after
        it is kept until something else is done, so a rewind to a later tick goes forward again. The state."""
        if self.window:
            raise GameError('rewind: not in a window, where no run is played twice the same')
        race = 0                                # where the last race of the journal begins
        for i in range(1, len(self.journal)):
            if self.journal[i][1]['sim'] < self.journal[i - 1][1]['sim']:
                race = i
        for e, after in zip(self.journal[race:], self.journal[race + 1:]):
            if e[0] == 'script' and e[1]['sim'] < tick < after[1]['sim']:
                raise GameError('rewind: "%s" ran from tick %d to %d: a tick outside it'
                                % (e[2], e[1]['sim'], after[1]['sim']))
        todo = self.journal[:race]
        for e in self.journal[race:]:           # to tick 0, all that led to the race: the menus are at tick 0 too
            if e[1]['sim'] > tick or (e[1]['sim'] == tick and (tick > 0 or e[1]['where'] == 'sim')):
                break
            todo.append(e)
        for e in todo:
            if e[0] == 'write' and e[4]:
                raise GameError('rewind: %s was given an address of this run, which is another in the next one' % e[2])
        if not self.journal or tick < 0 or max(e[1]['sim'] for e in self.journal[race:]) < tick:
            raise GameError('rewind: tick %d was not reached in this race' % tick)
        self.close()
        self.done = 0
        self._launch()
        for e in todo:
            self._to(e[1])
            self.done += 1
            if e[0] == 'script':
                try:
                    self.last = self._state(self.command('script ' + e[2]))
                except GameError:               # as it did
                    self.last = self.state()
            elif e[0] == 'write':
                self._poke(e[2], e[3])
        if self.last['where'] != 'sim':
            self._go('sim', 0)
        if self.last['sim'] < tick:
            self._go('sim', tick - self.last['sim'])
        if self.last['sim'] != tick or self.last['where'] != 'sim':
            raise GameError('rewind: stopped at tick %d (%s), not %d' % (self.last['sim'], self.last['where'], tick))
        return self.last

    def _to(self, state):
        """on to a stop of the same run"""
        n = state['clock'] - self.last['clock']
        if n > 0:
            self._go('clock', n)
        n = state['sim'] - self.last['sim']
        if state['where'] == 'sim' and (self.last['where'] != 'sim' or n > 0):
            self._go('sim', n)
        keys = ('clock', 'sim', 'where')
        if any(self.last[k] != state[k] for k in keys):
            raise GameError('the run is not the same: %s, not %s' % (self.last, state))

    def menu(self):
        """the screen of the menus and its selected entry, and the dialog that is up"""
        keys = ('screen', 'sel', 'kind', 'link', 'help', 'dialog', 'button', 'button_text', 'message')
        return {k: int(v) if k in ('sel', 'kind', 'dialog', 'button') else v
                for k, v in zip(keys, self.command('menu').split('\t'))}

    def screenshot(self):
        """the last frame presented, a PNG (a Game with options=['--driver', 'builtin'])"""
        path = os.path.join(self.dir, 'nfs4_shot.png')
        self.command('shot')
        with open(path, 'rb') as f:
            png = f.read()
        os.remove(path)
        return png

    # ---- its memory (tools/debug/gamedata.py gives the addresses their names) ----
    def memory(self, address, size):
        out = []
        while size > 0:
            n = min(size, 0x10000)
            out.append(bytes.fromhex(self.command('read %x %d' % (address, n))))
            address, size = address + n, size - n
        return b''.join(out)

    def snapshot(self, scope='all'):
        """the state of the game without what two equal runs have different: [bytes], for Data.parts(scope)"""
        return [self.memory(a, step * (count - 1) + size) for a, size, step, count in self.data.parts(scope)]

    def hashes(self, ticks, scope='all'):
        """goes on for so many simulation ticks: {tick: a hash of the state before it}"""
        self.command('hash')
        for a, size, step, count in self.data.parts(scope):
            self.command('hash %x %d %d %d' % (a, size, step, count))
        try:
            self.run(ticks)
            return {int(k): v for k, v in (x.split(':') for x in self.command('hashes').split())}
        finally:
            if self.sock is not None:
                self.command('hash')

    def poke(self, address, raw):
        for i in range(0, len(raw), 0x4000):
            self.command('write %x %s' % (address + i, raw[i:i + 0x4000].hex()))

    @property
    def data(self):
        """the names of the data of this executable"""
        if self._data is None:
            self._data = Data(os.path.join(self.dir, 'linked.map'))
        return self._data

    def read(self, expr, depth=2):
        return self.data.read(self.memory, expr, depth)[1]

    def write(self, expr, value):
        ref = self._poke(expr, value)
        raw = self.memory(ref.addr, 8 * math.prod(ref.dims)) if ref.ptrs else b''
        places = struct.unpack('<%dQ' % (len(raw) // 8), raw)
        self._note('write', self.last, expr, value, expr.strip()[:2].lower() == '0x'
                   or any(p and self.data.symbol(p) is None for p in places))
        return ref

    def _poke(self, expr, value):
        ref, raw = self.data.encode(self.memory, expr, value)
        self.poke(ref.addr, raw)
        return ref


def compare(a, b, ticks, scope='cars', tolerance=0.0, fields=()):
    """Two games stopped before the same simulation tick go on together, up to so many ticks, to the first tick with a
    different state. Returns (that tick or None, [(Ref, value in a, value in b)]); the games are left there. scope: 'cars'
    or 'all' (Data.parts). With a tolerance for floats, or with only some fields of Car, just the cars, which are then
    read at every tick; without, hashes made by the games find the tick, and a rewind takes them back to it."""
    if a.window or b.window:
        raise GameError('compare: not with a game in its window')
    if any(g.last['where'] != 'sim' for g in (a, b)) or a.last['sim'] != b.last['sim']:
        raise GameError('compare: both must be stopped before the same simulation tick (run with unit sim)')
    exact = not tolerance and not fields
    if not exact and scope != 'cars':
        raise GameError('compare: a tolerance and fields are for the cars only')

    def differences():
        out = a.data.differences(scope, a.snapshot(scope), b.snapshot(scope))
        if fields:
            out = [d for d in out if any(re.match(r'g_cars\[\d+\]\.%s(?!\w)' % re.escape(f), d[0].text) for f in fields)]
        return [d for d in out if not (isinstance(d[1], float) and isinstance(d[2], float)
                                       and abs(d[1] - d[2]) <= tolerance)]

    for f in fields:
        a.data.resolve(a.memory, 'g_cars[0].' + f)              # DataError for a wrong one
    d = differences()
    if d:
        return a.last['sim'], d
    end = a.last['sim'] + ticks
    with ThreadPoolExecutor(2) as pool:
        both = lambda f: list(pool.map(f, (a, b)))              # noqa: E731
        while a.last['sim'] < end:
            if not exact:
                s = both(lambda g: g.run(1))
                d = differences()
                if d or any(x['why'] != 'tick' for x in s):
                    return (a.last['sim'] if d else None), d
                continue
            x, y = both(lambda g: g.hashes(min(256, end - g.last['sim']), scope))
            wrong = [t for t in sorted(x.keys() | y.keys()) if x.get(t) != y.get(t)]
            if wrong:
                if wrong[0] not in x or wrong[0] not in y:
                    raise GameError('compare: only one of them reached tick %d' % wrong[0])
                both(lambda g: g.rewind(wrong[0]))
                d = differences()
                if not d:
                    raise GameError('compare: different at tick %d, but not when played again' % wrong[0])
                return wrong[0], d
            if a.last['why'] != 'tick':
                break                                           # the race is over in both
    return None, []
