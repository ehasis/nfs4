"""MCP server of the debugging channel (spec A14): lets an agent run the headless build of the game, stop it between two
ticks, look at its data by name, change it and send it keys. Claude Code starts it from .mcp.json; by hand:

    python -I tools/debug/mcp_server.py         JSON-RPC, a message per line, on stdin and stdout

Only the standard library. The games are those of tools/debug/gamelink.py, each in a sandbox of its own; they end with
the server. tools/debug/mcp_test.py tests it as a client; docs/testing.md tells how to use it.
"""
import base64
import json
import os
import re
import shlex
import subprocess
import sys
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gamedata import DataError  # noqa: E402
from gamelink import ROOT, SANDBOX, Game, GameError, GameGone, compare, running, windows  # noqa: E402

PROTOCOLS = ('2025-11-25', '2025-06-18', '2025-03-26', '2024-11-05')
LOGS = os.path.join(ROOT, 'build', 'mcp')
MAX_TEXT = 60000                        # characters of an answer
BUILDS = ['clang', 'gcc', 'x87']
SLOTS = 8

INSTRUCTIONS = """\
Debugging sessions of the recompiled Need for Speed: High Stakes (headless build, deterministic clock, no window). A game
only moves inside a call: between calls it is stopped, whole, between two ticks. A race runs 64 simulation ticks a
second (the cars wait 512 ticks for the start), the clock 128 ticks a second.
Typical: start with args "--race --track Snowy --car LDIA --auto", run 600 ticks (or until a condition), cars, read, write,
run again. Without --race the game opens in the menus: use command ("click B01", "waitmenu main"). Build first:
HEADLESS=1 FAST=1 bash tools/build.sh (X87=1 or GCC=1 for the others).
start with window, and attach, are for a game that the user plays on the screen: ask the user before opening one."""


class ToolError(Exception):
    """what the agent did wrong, or the end of a game"""


def lock(f):
    """takes the file for this process; False when another one has it"""
    try:
        if sys.platform == 'win32':
            import msvcrt
            msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return True
    except OSError:
        return False


class Session:
    def __init__(self, name, args, build, exe, video, window):
        self.name = name
        os.makedirs(LOGS, exist_ok=True)
        for i in range(1, SLOTS + 1):           # a sandbox that no session of this or of another server uses
            self.slot = open(os.path.join(LOGS, 'slot%d.lock' % i), 'a+b')
            if lock(self.slot) and not running('%s-mcp%d' % (SANDBOX, i)):      # a game in its window outlives its server
                break
            self.slot.close()
        else:
            raise ToolError('%d sessions are open already' % SLOTS)
        try:
            self.game = Game(args, name='mcp%d' % i, build=build, exe=exe,
                             options=['--driver', 'builtin'] if video and not window else [], window=window)
            if window:
                hang_watch(self.game)
        except BaseException:
            self.slot.close()
            raise

    @classmethod
    def of(cls, name, game):
        """a game somebody else started"""
        s = cls.__new__(cls)
        s.name, s.game, s.slot = name, game, None
        return s

    def close(self, end=False):
        """end: also a game in its window, which else goes on alone"""
        try:
            if end and self.game.window and self.game.sock is not None:
                self.game.quit()
            self.game.close()
        finally:
            if self.slot is not None:
                self.slot.close()


def hang_watch(game):
    """tools/debug/hang_watch.py beside a game in its window: the player cannot report a hang without closing the game"""
    subprocess.Popen([sys.executable, '-I', os.path.join(HERE, 'hang_watch.py'), '--pid', str(game.pid)],
                     stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


sessions = {}
ended = {}                              # name -> the output of the last game of that name


def session(a):
    name = a.get('session', 'main')
    if name not in sessions:
        raise ToolError('no session %s%s; start one' % (name, '; open: ' + ', '.join(sessions) if sessions else ''))
    return sessions[name]


def post_mortem(output):
    """the part of the output of headless_run.py that tells how a game ended"""
    out = re.findall(r'^exit code: .*$', output, re.M)
    out += re.findall(r'^nfs4: .*$', output, re.M)[:5]
    out += [x.strip() for x in re.findall(r'^.*MessageBox .*$', output, re.M)[:5]]
    out += [x.strip() for x in re.findall(r'^.*\bFAIL\b.*$', output, re.M)[-5:]]
    parts = dict(re.findall(r'^---- (\S+)\n(.*?)(?=^---- |\Z)', output.replace('\r', ''), re.M | re.S))
    if 'nfs4_fault.log' in parts:
        out += ['nfs4_fault.log:'] + parts['nfs4_fault.log'].splitlines()[:20]
    if not out:
        out = output.splitlines()[-30:]
    return '\n'.join(out)


def finish(name, output, end=False):
    s = sessions.pop(name, None)
    if s is not None:
        s.close(end)
    ended[name] = output
    return post_mortem(output)


# ---- the tools ----
TOOLS = {}
SESSION = {'type': 'string', 'description': 'name of the session (default main)'}
EXPR = ('a name of the data with any of [i], .field and ->field, e.g. g_track, g_cars[0].pos, '
        'g_car_ptrs_all[2]->perf, g_menu_current_screen->name; "as <type>" at the end reads it as another type, '
        'e.g. "g_cam_active[0][0] as int[90]", the int[90] that the pointer g_cam_active[0] points to')


def tool(description, required=(), **props):
    def add(f):
        TOOLS[f.__name__.removesuffix('_')] = (f, {
            'name': f.__name__.removesuffix('_'), 'description': description,
            'inputSchema': {'type': 'object', 'properties': props, 'required': list(required),
                            'additionalProperties': False}})
        return f
    return add


def where(g, state):
    """the state of a stop, with the screen of the menus when there is no race"""
    out = dict(state)
    if state['where'] == 'running':
        return out
    if state['sim'] == 0 or state['over']:
        out['menu'] = {k: v for k, v in g.menu().items() if v not in ('', None)}
    return out


@tool('Starts a game and stops it: with --race, the race loaded, before its first tick; without, at the first screen of '
      'the menus. Up to %d sessions.' % SLOTS,
      session=dict(SESSION, description='a name for it (default main); a session with that name is ended'),
      args={'type': 'string', 'description':
            'command line of the game, e.g. "--race --track Snowy --car LDIA --laps 1 --auto" (--auto: the autopilot '
            'drives). --help or --list show the options, tracks and cars. Empty: the menus'},
      build={'type': 'string', 'enum': BUILDS, 'description': 'default clang (the code of the product); x87: the '
             'floating point of the original'},
      exe={'type': 'string', 'description': 'path of another nfs4_sdl.exe of a headless build, with its linked.map beside '
           'it (e.g. one kept from before a change)'},
      video={'type': 'boolean', 'description': 'draws, for screenshot (default true; never in x87); false runs about 4 '
             'times faster'},
      window={'type': 'boolean', 'description': 'the game in its window on the screen of the user, who plays it with '
              'the controllers. ASK THE USER FIRST. It stops as the hidden ones do; resume lets the user play. No rewind '
              'or compare there'})
def start(a):
    name = a.get('session', 'main')
    if not re.fullmatch(r'\w{1,20}', name):
        raise ToolError('a session name has letters and digits only')
    build, exe = a.get('build', 'clang'), a.get('exe')
    video = a.get('video', build != 'x87')
    if video and build == 'x87':
        raise ToolError('the x87 build has no video driver: compare what it draws in the others')
    window = a.get('window', False)
    if window and build == 'x87':
        raise ToolError('the x87 build has no video driver')
    if exe and not (os.path.isfile(exe) and os.path.isfile(os.path.join(os.path.dirname(exe), 'linked.map'))):
        raise ToolError('%s: no such executable, or no linked.map beside it' % exe)
    try:
        args = shlex.split(a.get('args', ''))
    except ValueError as e:
        raise ToolError('args: %s' % e) from None
    if name in sessions:
        finish(name, 'replaced', end=True)
    try:
        s = Session(name, args, build, exe, video, window)
        try:
            state = s.game.load_race() if args else s.game.load_menus()
        except BaseException:
            s.close(end=True)
            raise
    except GameGone as e:                       # also --help and --list, which only print
        ended[name] = e.output
        if re.search(r'^exit code: 0 ', e.output, re.M):
            return re.split(r'^exit code:', e.output, flags=re.M)[0]
        raise ToolError('%s\n%s' % (e, post_mortem(e.output))) from None
    sessions[name] = s
    return {'session': name, 'build': build, **where(s.game, state)}


@tool('Takes hold of a game in its window, and stops it: one that the user started with "python -I tools/headless_run.py '
      '--debug --window [-- --race ...]", or one of a server that ended.', session=SESSION,
      sandbox={'type': 'string', 'description': 'which one, when there are several (the answer lists them)'})
def attach(a):
    name = a.get('session', 'main')
    if name in sessions:
        raise ToolError('session %s is open: stop it, or give another name' % name)
    there = {os.path.basename(f): f for f in windows()}
    which = a.get('sandbox') or (list(there)[0] if len(there) == 1 else None)
    if which not in there:
        raise ToolError('which one? sandbox: ' + ', '.join(there) if there else 'no game with --debug --window is running')
    g = Game.attach(there[which])
    hang_watch(g)
    sessions[name] = Session.of(name, g)
    return {'session': name, 'build': g.build, **where(g, g.last)}


@tool('Only for a game in its window: lets the user play, until pause or until all the conditions hold. Answers at once; '
      'then call wait.', session=SESSION,
      until={'type': 'array', 'items': {'type': 'string'}, 'maxItems': 8, 'description': 'as in run'})
def resume(a):
    session(a).game.resume(a.get('until', ()))
    return 'the game goes on'


@tool('After resume: waits for its conditions, at most so many seconds. why is condition when they held (the game is stopped '
      'there), running when not yet.', required=['seconds'], session=SESSION,
      seconds={'type': 'integer', 'minimum': 1, 'maximum': 600})
def wait(a):
    g = session(a).game
    return where(g, g.wait(a['seconds']))


@tool('Stops a game in its window that is running.', session=SESSION)
def pause(a):
    g = session(a).game
    return where(g, g.pause())


@tool('Ends a session, and its game.', session=SESSION)
def stop(a):
    s = session(a)
    s.game.quit()
    return finish(s.name, s.game.output)


@tool('The open sessions, with where each one is and what was written in it.')
def sessions_(a):
    out = []
    for n, s in list(sessions.items()):
        try:
            state = s.game.state()
        except GameGone as e:                   # that one, not the session this call would be about
            out.append({'session': n, 'ended': finish(n, e.output)})
            continue
        out.append({'session': n, 'build': s.game.build, 'args': ' '.join(s.game.args), **state,
                    'writes': [{'tick': e[1]['sim'], 'name': e[2], 'value': e[3]}
                               for e in s.game.journal[:s.game.done] if e[0] == 'write']})
    return out


@tool('Lets the game go on for some ticks, or until all the conditions hold, and stops it again. The answer says why it '
      'stopped: tick (all the ticks ran: a condition given did not happen), condition, or limit (too much of the clock '
      'went by without the simulation getting there: the race is over, or never started).', required=['ticks'],
      session=SESSION, ticks={'type': 'integer', 'minimum': 1, 'maximum': 1000000},
      unit={'type': 'string', 'enum': ['sim', 'clock'], 'description':
            'sim: ticks of the race, 64 a second (default); clock: 128 a second, for the menus'},
      until={'type': 'array', 'items': {'type': 'string'}, 'maxItems': 8, 'description':
             'conditions, e.g. ["g_cars[0].speed_xz > 60", "g_cars[0].lap changed"]: == != < <= > >= and a number, or '
             'changed'},
      max_clock={'type': 'integer', 'minimum': 1, 'description': 'the limit, in clock ticks'})
def run(a):
    s = session(a)
    st = s.game.run(a['ticks'], a.get('unit', 'sim'), a.get('max_clock'), a.get('until', ()))
    return where(s.game, st)


@tool('Reads data by name. ' + EXPR[0].upper() + EXPR[1:] + '. A pointer shows its address and what it is.',
      required=['names'], session=SESSION, names={'type': 'array', 'items': {'type': 'string'}, 'minItems': 1},
      depth={'type': 'integer', 'minimum': 1, 'maximum': 5, 'description': 'structs inside structs (default 2)'})
def read(a):
    g, out = session(a).game, {}
    for n in a['names']:
        try:
            ref, v = g.data.read(g.memory, n, a.get('depth', 2))
            out[n] = {'type': ref.type(), 'at': '0x%x' % ref.addr, 'value': v}
        except (DataError, GameError) as e:
            out[n] = {'error': str(e)}
    if all('error' in v for v in out.values()):
        raise ToolError('\n'.join('%s: %s' % (n, v['error']) for n, v in out.items()))
    return out


@tool('Writes one datum by name (' + EXPR + ') and reads it back. For debugging: the game itself is not changed.',
      required=['name', 'value'], session=SESSION, name={'type': 'string'},
      value={'description': 'a number, a list for an array, a string for a char array'})
def write(a):
    s = session(a)
    g = s.game
    before = g.read(a['name'])
    g.write(a['name'], a['value'])
    return {'before': before, 'now': g.read(a['name'])}


@tool('Finds names of the data and fields of the structs by a regular expression, in the names, the old names and the '
      'notes.', required=['text'], session=SESSION, text={'type': 'string'},
      limit={'type': 'integer', 'minimum': 1, 'maximum': 500})
def find(a):
    names, n, fields, m = session(a).game.data.find(a['text'], a.get('limit', 40))
    out = ['%s  (%s)%s' % (x, t, '  ' + note if note else '') for x, t, note in names]
    out += ['field %s.%s  (%s)' % x for x in fields]
    out.append('%d names, %d fields%s' % (n, m, '' if n <= len(names) and m <= len(fields) else ' (limit more)'))
    return '\n'.join(out)


@tool('The cars of the race: the player is 0 (0 and 1 in split screen).', session=SESSION)
def cars(a):
    g, out = session(a).game, []
    for i in range(max(0, min(16, g.read('g_all_car_count')))):
        if g.read('g_car_ptrs_all[%d]' % i) is None:
            continue
        c = g.read('g_car_ptrs_all[%d][0]' % i, 2)
        out.append({'i': i, 'id': c['car_id'], 'place': c['place'], 'lap': c['lap'], 'node': c['track_pos']['node'],
                    'state': c['race_state'], 'speed': c['speed_xz'], 'pos': c['pos'], 'vel': c['vel']})
    return out


@tool('Goes back to a simulation tick of the race: plays the session again from its start, with the commands and writes '
      'made before that tick, and stops there. What was made later is kept until you do something else, so a rewind to a '
      'later tick goes forward again with it.', required=['tick'], session=SESSION,
      tick={'type': 'integer', 'minimum': 0})
def rewind(a):
    s = session(a)
    return where(s.game, s.game.rewind(a['tick']))


@tool('Runs two sessions together to the first simulation tick where their states differ, and says what is different; both '
      'are left stopped there. Start them with the same args (e.g. build clang and x87, or exe with the one of before a '
      'change) and stop both before the same tick. Equal floats of clang and x87 are rare: give a tolerance.',
      required=['a', 'b', 'ticks'], a={'type': 'string', 'description': 'a session'}, b={'type': 'string'},
      ticks={'type': 'integer', 'minimum': 1, 'maximum': 100000, 'description': 'how far to go at most'},
      scope={'type': 'string', 'enum': ['cars', 'all'], 'description': 'cars: the whole Car of each (default); all: all the '
             'data of the game too'},
      tolerance={'type': 'number', 'minimum': 0, 'description': 'how far apart floats may be; only with scope cars'},
      fields={'type': 'array', 'items': {'type': 'string'}, 'description':
              'only these fields of the cars, e.g. ["pos", "track_pos.node"]'},
      limit={'type': 'integer', 'minimum': 1, 'maximum': 500, 'description': 'differences to show (default 40)'})
def compare_(a):
    if a['a'] == a['b']:
        raise ToolError('two different sessions')
    ga, gb = session({'session': a['a']}).game, session({'session': a['b']}).game
    try:
        tick, d = compare(ga, gb, a['ticks'], a.get('scope', 'cars'), a.get('tolerance', 0), a.get('fields', ()))
    except GameGone:
        gone = [(n, finish(n, g.output)) for n, g in ((a['a'], ga), (a['b'], gb)) if g.output is not None]
        raise ToolError('\n'.join('session %s is over:\n%s' % x for x in gone)) from None
    if tick is None:
        return 'no difference up to tick %d' % min(ga.last['sim'], gb.last['sim'])
    out = ['first difference before tick %d: %d values' % (tick, len(d))]
    out += ['%s (%s): %s %r, %s %r' % (r.text, r.type(), a['a'], x, a['b'], y) for r, x, y in d[:a.get('limit', 40)]]
    return '\n'.join(out)


@tool('The screen: the last frame the game presented (640x480 in the menus; at most a frame before the stop).',
      session=SESSION)
def screenshot(a):
    s = session(a)
    if s.game.build == 'x87':
        raise ToolError('the x87 build has no video driver')
    return [{'type': 'image', 'data': base64.b64encode(s.game.screenshot()).decode(), 'mimeType': 'image/png'}]


@tool('A command of the headless scripts (the list is at the top of src/headless/headless.c): key up, down enter, up enter, '
      'hold left 500, holdsim up 128, click B01, focus #3, answer 0, waitmenu main, waitui, waitrace, seed 7, '
      'autodrive 0... The clock runs while the command needs it.', required=['line'], session=SESSION,
      line={'type': 'string'})
def command(a):
    s = session(a)
    line = a['line'].strip()
    if '\n' in line or not line or line.split()[0].lower() in ('end', 'kill'):
        raise ToolError('one command, not end or kill (use stop)')
    return where(s.game, s.game.script(line))


@tool('The log of a session, open or the last ended with that name.', session=SESSION,
      which={'type': 'string', 'enum': ['headless', 'sdl', 'fault', 'all'], 'description':
             'default headless; all: everything an ended session printed'},
      pattern={'type': 'string', 'description': 'only the lines with this regular expression'},
      lines={'type': 'integer', 'minimum': 1, 'maximum': 1000, 'description': 'the last ones (default 60)'})
def log(a):
    name, which = a.get('session', 'main'), a.get('which', 'headless')
    if name in sessions:
        path = os.path.join(sessions[name].game.dir, 'nfs4_%s.log' % ('headless' if which == 'all' else which))
        if not os.path.exists(path):
            return 'no %s log' % which
        with open(path, encoding='latin-1') as f:
            text = f.read()
    elif name in ended:
        text = ended[name].replace('\r', '')
        if which != 'all':
            m = re.search(r'^---- nfs4_%s\.log\n(.*?)(?=^---- |\Z)' % which, text, re.M | re.S)
            text = m.group(1) if m else 'no %s log' % which
    else:
        session(a)
    rows = [x for x in text.splitlines() if x.strip()]
    if a.get('pattern'):
        try:
            rows = [x for x in rows if re.search(a['pattern'], x)]
        except re.error as e:
            raise ToolError('pattern: %s' % e) from None
    return '\n'.join(rows[-a.get('lines', 60):]) or 'nothing'


# ---- MCP ----
def check(schema, a):
    """the arguments against the schema of the tool, as far as the tools use it"""
    kinds = {'string': str, 'integer': int, 'boolean': bool, 'array': list, 'number': (int, float)}
    if not isinstance(a, dict):
        raise ToolError('arguments: an object')
    for k in schema['required']:
        if k not in a:
            raise ToolError('missing argument: %s' % k)
    for k, v in a.items():
        p = schema['properties'].get(k)
        if p is None:
            raise ToolError('no argument %s; there are: %s' % (k, ', '.join(schema['properties'])))
        t = kinds.get(p.get('type'))
        if t and (not isinstance(v, t) or t is int and isinstance(v, bool)):
            raise ToolError('%s: not of type %s' % (k, p['type']))
        if 'enum' in p and v not in p['enum']:
            raise ToolError('%s: one of %s' % (k, ', '.join(p['enum'])))
        if t is int and not p.get('minimum', v) <= v <= p.get('maximum', v):
            raise ToolError('%s: from %s to %s' % (k, p.get('minimum'), p.get('maximum', 'any')))
        if t is list and not all(isinstance(x, str) for x in v):
            raise ToolError('%s: a list of strings' % k)


def dump(v):
    """JSON with a line per item of the top level"""
    if isinstance(v, dict) and v:
        return '{\n' + ',\n'.join(' %s: %s' % (json.dumps(k), json.dumps(x, ensure_ascii=False)) for k, x in v.items()) + '\n}'
    if isinstance(v, list) and v:
        return '[\n' + ',\n'.join(' ' + json.dumps(x, ensure_ascii=False) for x in v) + '\n]'
    return json.dumps(v)


def call(name, a):
    f, spec = TOOLS[name]
    bad = False
    try:
        check(spec['inputSchema'], a)
        r = f(a)
    except (ToolError, DataError, GameError) as e:
        r, bad = str(e), True
    except GameGone as e:
        r, bad = '%s: the session is over\n%s' % (e, finish(a.get('session', 'main'), e.output)), True
    except Exception:
        r, bad = 'error of the server:\n' + traceback.format_exc(), True
    if isinstance(r, list) and r and isinstance(r[0], dict) and r[0].get('type') in ('image', 'text'):
        return {'content': r}                   # already content
    text = r if isinstance(r, str) else dump(r)
    if len(text) > MAX_TEXT:
        text = text[:MAX_TEXT] + '\n... (%d characters more: ask for less)' % (len(text) - MAX_TEXT)
    return {'content': [{'type': 'text', 'text': text}], **({'isError': True} if bad else {})}


def answer(m):
    """the result of a request; KeyError for a method or a tool that does not exist"""
    method, p = m['method'], m.get('params') or {}
    if method == 'initialize':
        v = p.get('protocolVersion')
        return {'protocolVersion': v if v in PROTOCOLS else PROTOCOLS[0], 'capabilities': {'tools': {}},
                'serverInfo': {'name': 'nfs4-debug', 'version': '1'}, 'instructions': INSTRUCTIONS}
    if method == 'ping':
        return {}
    if method == 'tools/list':
        return {'tools': [spec for _, spec in TOOLS.values()]}
    if method == 'tools/call' and p.get('name') in TOOLS:
        return call(p['name'], p.get('arguments') or {})
    raise KeyError(p.get('name') if method == 'tools/call' else method)


def main():
    out = sys.stdout.buffer
    sys.stdout = sys.stderr                     # nothing but messages goes to the client
    try:
        for line in sys.stdin.buffer:
            if not line.strip():
                continue
            reply = {'jsonrpc': '2.0', 'id': None}
            try:
                m = json.loads(line)
                if 'id' not in m or 'method' not in m:
                    continue                    # a notification, or an answer to nothing we asked
                reply['id'] = m['id']
                reply['result'] = answer(m)
            except KeyError as e:
                reply['error'] = {'code': -32601, 'message': 'no such method or tool: %s' % e}
            except (ValueError, TypeError, AttributeError) as e:
                reply['error'] = {'code': -32700, 'message': 'not a JSON-RPC message: %s' % e}
            out.write(json.dumps(reply, ensure_ascii=False).encode('utf-8') + b'\n')
            out.flush()
    except (KeyboardInterrupt, BrokenPipeError):
        pass
    finally:
        for name in list(sessions):
            sessions.pop(name).close()


if __name__ == '__main__':
    main()
