"""Runs a headless build with a script: the SDL one by default (build/headless-sdl/nfs4_sdl.exe, HEADLESS=1 bash
tools/build.sh; spec R05), also for --record and --watch (spec R07 T03: the window shown, the real keyboard and the
built-in video driver). The Win32 headless build (--build normal) went with spec R07. --build clang (spec R08b D29):
the Clang build (build/headless-sdl, build/sdl with --sdl), with the null driver built in (spec R10a D17);
--build gcc (spec R08c D38) the GCC build (build/gcc-*; GCC=1 bash tools/build.sh); --build x87 the x87 build of
verification (build/x87-headless-sdl; X87=1 HEADLESS=1, spec R09b D18). All x86-64 since spec R09c (the i686 builds:
the tag i686-final). --build linux and linux-gcc (spec R10a D19): the Linux builds (build/linux-*), run in the WSL;
started on Windows, the whole command goes to the WSL (tools/wsl.py).

Runs in build/game-sandbox (make_sandbox: the game folder through junctions, with its own SaveData restored from the
snapshot tests/headless/savedata before every run), or in the game folder itself with --real. Copies the exe there as
nfs4_sdl_h.exe, runs it there (its working
directory) with NFS4H_SCRIPT=<script>, waits, and prints the exit code and the logs (nfs4_headless.log,
nullthrash.log, nfs4_fault.log of faults).

On Linux the game is the copy ~/nfs4hs (tools/linux_game.py, spec R10a D5) and the sandbox ~/nfs4hs-sandbox, both on
the ext4 of the WSL: its folders are symbolic links to those of the copy, the exe runs as nfs4_sdl_h, SDL comes
from the system (libSDL3.so.0), and SDL has no screen (SDL_VIDEO_DRIVER=offscreen, SDL_AUDIO_DRIVER=dummy) unless the
mode is visible. A thread dump before a kill goes through gdb (tools/debug/thread_dump_gdb.py), and the exe being a
PIE, the eip of the logs gets its name from the map plus the base the run logs ('image base').

Usage: python -I tools/headless_run.py <script> [--timeout S] [--ini Key=Value;...] [--exe path]
       python -I tools/headless_run.py --record <out.txt>
   --record: the record mode (visible game, its own driver and sound, real input): the keys that reach the game
   window are written as a headless script to <out.txt> (keyboard only; close the game from its menu).
       python -I tools/headless_run.py [<script>] [options] -- <arguments of the game>
   what comes after -- goes to the game (spec A13: --race and its options, src/runtime/quickrace.c); no script needed
       python -I tools/headless_run.py --debug [options] [-- <arguments of the game>]
   --debug: the debugging channel instead of a script (spec A14, src/headless/hl_debug.c): the game waits for a client
   (tools/debug/gamelink.py, tools/debug/mcp_server.py), which finds it by nfs4_debug.txt in the folder of the run
       python -I tools/headless_run.py --debug --window [-- <arguments of the game>]
   --window: the same with the game in its window, played by hand with its mouse and controllers; it does not wait for
   the client, which may come at any time (the tool attach of mcp_server.py), and starts with the player's options, as
   --sdl. Run tools/debug/hang_watch.py beside it
       python -I tools/headless_run.py <script> --watch
   --watch: the watch mode (visible game, its own driver and sound, real input) with the script on top; the
   player's first Esc cancels the script (and does not reach the game), then the player goes on alone.
"""
import argparse
import bisect
import hashlib
import os
import re
import secrets
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe_image import LLD_BASE, map_functions  # noqa: E402  (lld's map, spec R08b D28)
from wsl import IS_LINUX, forward  # noqa: E402
import localcfg  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if IS_LINUX:                    # spec R10a D5/D19: the copy of the game and the sandbox on the ext4 of the WSL
    GAME = os.path.expanduser('~/nfs4hs')
    SANDBOX = os.path.expanduser('~/nfs4hs-sandbox')
    EXE, RUN_EXE = 'nfs4_sdl', 'nfs4_sdl_h'
else:
    GAME = localcfg.game_dir(required=False)      # game_dir of local.cfg
    SANDBOX = os.path.join(ROOT, 'build', 'game-sandbox')
    EXE, RUN_EXE = 'nfs4_sdl.exe', 'nfs4_sdl_h.exe'
BUILDS = ['clang', 'gcc', 'x87', 'linux', 'linux-gcc', 'linux-arm64']
# linux-arm64 (spec R11a T06): the ARM64 build runs by QEMU in the WSL (tools/linux/arm64_env.sh), and the limits in
# real time of the headless (the watchdog, the fallback of the clock) grow by this factor (NFS4H_SLOW overrides it)
QEMU = os.path.join(os.environ.get('NFS4_ARM64') or os.path.expanduser('~/nfs4-arm64'), 'qemu')
QEMU_SLOW = '20'
SAVE_SNAPSHOT = os.path.join(ROOT, 'tests', 'headless', 'savedata')     # tests/headless/savedata.md5 lists it
SAVE_LAYER = None      # --savedata NAME (or '#! savedata NAME' in the script): tests/headless/savedata-NAME on top of it
# files of the game folder the sandbox does not take: our exes and logs, and its own SaveData
# the SDL builds keep their options in a file of their own (spec A04): the sandbox never takes the player's, and
# channel F shows it as the config.dat it replaces (the references were made when the Win32 build wrote config.dat)
SDL_CONFIG = 'config_sdl.dat'
DEBUG_FILE = 'nfs4_debug.txt'          # --debug: where the game says how to reach it
DEBUG_EXE = 'nfs4_debug_exe.txt'       # and which executable it is, and whether in its window; its linked.map goes there too
DEBUG_HOLD = 'nfs4_debug_hold.txt'     # the game is stopped (headless.c); left behind by one that was killed like that
SKIP = {'savedata', DEBUG_FILE, DEBUG_EXE, DEBUG_HOLD, 'nfs4_headless.log', 'nullthrash.log', 'sdl3thrash.log', 'nfs4_fault.log', 'nfs4_record.txt', 'nfs4_trace.txt'}


def copy_retry(src, dst, seconds=10):
    """shutil.copy2 that waits for a file still held by the previous run (its process ending, an antivirus scan)."""
    t0 = time.time()
    while True:
        try:
            return shutil.copy2(src, dst)
        except OSError as e:
            # in use (PermissionError), or the image of the previous run still mapped (WinError 1224,
            # ERROR_USER_MAPPED_FILE: an OSError, not a PermissionError; R08a, one --stress round lost to it)
            if not (isinstance(e, PermissionError) or getattr(e, 'winerror', None) == 1224) \
                    or time.time() - t0 > seconds:
                raise
            time.sleep(0.2)


def make_sandbox(game, sandbox, restore_save):
    """build/game-sandbox: the game folder without touching it. Its folders (Data, drivers, ...) are junctions to the
    game's (symbolic links on Linux), its small files (dlls, inis, confs) copies, and its SaveData a folder of its own: the part the game only
    reads copied from the game's SaveData, the part it writes restored from the snapshot (tests/headless/savedata, only
    those files) before every run unless --keep-save. Every run starts from the same saves, and the player's own
    SaveData is never written."""
    os.makedirs(sandbox, exist_ok=True)
    for entry in os.listdir(game):
        low = entry.lower()
        if low in SKIP or low.endswith('.exe'):
            continue
        src = os.path.join(game, entry)
        dst = os.path.join(sandbox, entry)
        if os.path.isdir(src):
            if IS_LINUX:
                if not os.path.islink(dst) or os.readlink(dst) != src:
                    if os.path.lexists(dst):
                        os.remove(dst)
                    os.symlink(src, dst)
            elif not os.path.exists(dst):
                subprocess.run(['cmd', '/c', 'mklink', '/J', dst, src], check=True, capture_output=True)
        elif not os.path.exists(dst) or os.path.getmtime(dst) != os.path.getmtime(src) \
                or os.path.getsize(dst) != os.path.getsize(src):
            copy_retry(src, dst)
    save = os.path.join(sandbox, 'SaveData')
    if os.path.islink(save) or (hasattr(os.path, 'isjunction') and os.path.isjunction(save)):
        sys.exit('%s is a link: refusing to touch it' % save)
    # the part of SaveData the game does not write (all that is not in the snapshot: the add-on cars in CARS, ~36 MB,
    # Carlist.hsc, the car.FEC never written): copied from the game folder, again whenever the sandbox's copy
    # differs (so a run that wrote one of them gets it back)
    game_save = os.path.join(game, 'SaveData')
    for d, _, _ in os.walk(game_save):          # the folder tree of the game's, empty folders included
        os.makedirs(os.path.join(save, os.path.relpath(d, game_save)), exist_ok=True)
    static_list = static_save_files(game_save)
    for path in static_list:
        src = os.path.join(game_save, path)
        dst = os.path.join(save, path)
        if not os.path.exists(dst) or os.path.getmtime(dst) != os.path.getmtime(src) \
                or os.path.getsize(dst) != os.path.getsize(src):
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            copy_retry(src, dst)
    # the part the game writes (the snapshot: files written since the install, in the root, CARSPECS, DB, SAVES and
    # some CARS/*/car.FEC): restored before every run; whatever else the game created there last time goes away
    if restore_save or not os.path.exists(os.path.join(save, 'config.dat')):
        static = {p.lower() for p in static_list}
        for path in walk_files(save):
            if path.lower() not in static:
                os.remove(os.path.join(save, path))
        for path, src in snapshot_files().values():
            dst = os.path.join(save, path)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            copy_retry(src, dst)


def walk_files(top):
    """Every file under top, as paths relative to it."""
    out = []
    for d, _, files in os.walk(top):
        out += [os.path.relpath(os.path.join(d, f), top) for f in files]
    return out


def snapshot_files():
    """The snapshot the sandbox starts from: {lowercase path: (path, file)}, the files of tests/headless/savedata with
    those of the layer (--savedata: tests/headless/savedata-NAME, only the files that differ, tests/headless/
    savedata-NAME.md5) over them."""
    out = {}
    for top in [SAVE_SNAPSHOT] + ([SAVE_LAYER] if SAVE_LAYER else []):
        for p in walk_files(top):
            out[p.lower()] = (p, os.path.join(top, p))
    return out


def static_save_files(game_save):
    """The files of the game's SaveData that are not in the snapshot (the snapshot holds only what the game has
    written since the install)."""
    if not os.path.isdir(SAVE_SNAPSHOT):
        sys.exit('no SaveData snapshot in %s' % SAVE_SNAPSHOT)
    snap = snapshot_files()
    return [p for p in walk_files(game_save) if p.lower() not in snap and p.lower() != SDL_CONFIG.lower()]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('script', nargs='?')
    ap.add_argument('--record', help='record mode: write the script of the keys pressed to this file')
    ap.add_argument('--det', action='store_true',
                    help='deterministic clock (NFS4H_DET=1): game time moves only where the game waits for it')
    ap.add_argument('--trace', help='with --det: copy the per-tick trace (nfs4_trace.txt) to this file')
    ap.add_argument('--channels', help='with --det: the trace channels to write (letters, NFS4H_CHANNELS; '
                                       'default all: see src/headless/headless.c, hl_trace_tick)')
    ap.add_argument('--fine', action='store_true',
                    help='with --det: the hash channels (R, A) once per virtual tick instead of per 32 ticks, to find '
                         'the frame of a difference (compare with a --fine run of the reference build)')
    ap.add_argument('--wav', help='with --det: also write the audio the game mixed to this WAV file')
    ap.add_argument('--no-sound', action='store_true',
                    help='with --det: sound off (the null sound driver is not started; no channel A)')
    ap.add_argument('--watch', action='store_true',
                    help='watch mode: the script on the visible game; Esc hands it over to the player')
    ap.add_argument('--debug', action='store_true',
                    help='the debugging channel instead of a script, always with the deterministic clock (spec A14)')
    ap.add_argument('--window', action='store_true', help='with --debug: the game in its window, with the real clock')
    ap.add_argument('--timeout', type=int, default=300, help='watchdog of the game, in seconds')
    ap.add_argument('--ini', default='', help='[NFS4] overrides, "Key=Value;Key=Value"')
    ap.add_argument('--driver', default='null', choices=['null', 'builtin'],
                    help='THRASH driver: null (default, draws nothing) or builtin (the driver built into the SDL '
                         'builds, spec R04; the sdl3 DLL went with spec R07)')
    ap.add_argument('--dump', help='builtin driver: write the presented frames as PNG into this folder')
    ap.add_argument('--dump-every', type=int, default=30, help='with --dump: one frame every N flips')
    ap.add_argument('--sdl', action='store_true',
                    help='the normal build (bash tools/build.sh, build/sdl), not the headless one: played by hand, '
                         'visible, with its built-in video driver; SDL3.dll goes next to the exe. It starts with the '
                         'options of the game folder (SaveData/config_sdl.dat), read and never written')
    ap.add_argument('--exe', default=None)
    ap.add_argument('--build', default=None, choices=BUILDS,
                    help='the build: clang (tools/build.sh), gcc (GCC=1 tools/build.sh, spec R08c) or x87 (X87=1 '
                         'HEADLESS=1, headless only, spec R09b D18); x86-64 since spec R09c. linux (the default on '
                         'Linux) and linux-gcc: the Linux builds, in the WSL (spec R10a). linux-arm64: the ARM64 build, by '
                         'QEMU in the WSL (spec R11a)')
    ap.add_argument('--game', default=GAME)
    ap.add_argument('--real', action='store_true',
                    help='run in the game folder itself (its own SaveData) instead of the sandbox')
    ap.add_argument('--savedata', metavar='NAME',
                    help='sandbox: start from the snapshot with the layer tests/headless/savedata-NAME over it (spec R05 '
                         'T05; default: a line "#! savedata NAME" of the script, else the snapshot alone)')
    ap.add_argument('--keep-save', action='store_true',
                    help='sandbox: keep its SaveData from the previous run instead of restoring the snapshot')
    ap.add_argument('--sandbox', metavar='NAME',
                    help='run in a sandbox of its own (build/game-sandbox-NAME), so that runs with different names can '
                         'go at the same time (spec A13; headless_check.py --jobs)')
    argv, game_args = sys.argv[1:], []
    if '--' in argv:                            # the arguments of the game (spec A13)
        argv, game_args = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    for i, arg in enumerate(game_args):         # the files of the game's arguments: from here, not from its folder
        m = re.fullmatch(r'(--summary=|--shot=\d+:)(.+)', arg)
        prev = game_args[i - 1] if i else ''
        if m:
            game_args[i] = m.group(1) + os.path.abspath(m.group(2))
        elif prev == '--summary':
            game_args[i] = os.path.abspath(arg)
        elif prev == '--shot' and ':' in arg:
            tick, path = arg.split(':', 1)
            game_args[i] = tick + ':' + os.path.abspath(path)
    a = ap.parse_args(argv)
    if a.sandbox:
        if a.real or not re.fullmatch(r'[A-Za-z0-9_]+', a.sandbox):
            ap.error('--sandbox takes a name of letters and digits, and not with --real')
        global SANDBOX
        SANDBOX += '-' + a.sandbox
    if a.build is None:
        a.build = 'linux' if IS_LINUX else 'clang'
    if a.build.startswith('linux') != IS_LINUX:
        if IS_LINUX:
            ap.error('--build %s is a Windows build' % a.build)
        return forward(__file__, sys.argv[1:])      # the Linux build runs in the WSL (spec R10a D19)
    if a.sdl:
        if a.script or a.record or a.watch or a.det:
            ap.error('--sdl is played by hand: no script, --record, --watch or --det')
        if a.driver == 'null':
            a.driver = 'builtin'
    elif a.debug:
        if a.script or a.record or a.watch:
            ap.error('--debug takes no script, --record or --watch')
        a.det = not a.window
        if a.window and a.build == 'x87':
            ap.error('the x87 build has no video driver')
    elif not a.script and not a.record and not game_args:
        ap.error('a script, --record or arguments of the game')
    if a.window and not a.debug:
        ap.error('--window goes with --debug')
    if a.exe is None:
        bdir = 'sdl' if a.sdl else 'headless-sdl'
        if a.build != 'clang':
            bdir = a.build + '-' + bdir
        a.exe = os.path.join(ROOT, 'build', bdir, EXE)

    if a.savedata is None and a.script:
        with open(a.script, encoding='utf-8', errors='replace') as f:
            for line in f:
                m = re.match(r'#!\s*savedata\s+(\S+)', line)
                if m:
                    a.savedata = m.group(1)
    if a.savedata:
        global SAVE_LAYER
        SAVE_LAYER = os.path.join(ROOT, 'tests', 'headless', 'savedata-' + a.savedata)
        if not os.path.isdir(SAVE_LAYER):
            ap.error('no SaveData layer %s' % SAVE_LAYER)
    if a.game is None:
        localcfg.game_dir()                   # exits with the hint
    if a.real:
        run_dir = a.game
    else:
        global SDL_CONFIG
        # the SDL builds' config file in the sandbox (spec A04): NFS4SDL_CONFIGFILE when set on purpose, before
        # make_sandbox, which keeps that file of the game folder out of it
        SDL_CONFIG = os.environ.get('NFS4SDL_CONFIGFILE') or SDL_CONFIG
        run_dir = SANDBOX
        make_sandbox(a.game, run_dir, not a.keep_save)
        own = os.path.join(a.game, 'SaveData', SDL_CONFIG)
        if (a.sdl or a.window) and not a.keep_save and os.path.exists(own):
            # played by hand: with the player's own options (controls, video, volumes), not those of the snapshot
            copy_retry(own, os.path.join(run_dir, 'SaveData', SDL_CONFIG))
    # the null driver is built into the headless exe since spec R10a (D17): nothing to install (until then
    # drivers/null/nullthra.dll and its thrash.ini, copied into the run folder)
    exe = os.path.join(run_dir, RUN_EXE)
    copy_retry(a.exe, exe)
    if not IS_LINUX:                            # on Linux the system's libSDL3.so.0 (spec R10a D3)
        copy_retry(os.path.join(os.path.dirname(a.exe), 'SDL3.dll'), os.path.join(run_dir, 'SDL3.dll'))
    logs = ['nfs4_headless.log', 'nullthrash.log', 'sdl3thrash.log', 'nfs4_sdl.log', 'nfs4_fault.log',
            'nfs4_record.txt']
    for f in logs + ['nfs4_trace.txt', DEBUG_FILE, DEBUG_EXE, DEBUG_HOLD]:
        try:
            os.remove(os.path.join(run_dir, f))
        except FileNotFoundError:
            pass
    game_dir = a.game                           # the game folder the sandbox was made from
    a.game = run_dir                            # from here on: where the game runs

    env = dict(os.environ)
    if a.sandbox:
        env['NFS4H_INSTANCE'] = a.sandbox       # its own single-instance mutex (src/platform/sdl_win32.c, sdl_posix.c)
    if not a.real:
        # the sandbox's nfs4.ini is a copy of the player's: its [SDL] ConfigFile must not decide the file (spec A04)
        env['NFS4SDL_CONFIGFILE'] = SDL_CONFIG
    # the WSLg (spec R10b T02, T03, D15): the GL is llvmpipe (software), what the Ubuntu's Mesa chooses by itself. The
    # GPU is GALLIUM_DRIVER=d3d12 (MESA_D3D12_DEFAULT_ADAPTER_NAME=<part of the name> chooses the card), but that
    # driver of Mesa 26.2 froze the game now and then (a mutex taken twice by the main thread in a glTexSubImage2D)
    if a.sdl:
        a.timeout = 24 * 3600                   # the player closes the game
    elif a.record:
        env['NFS4H_MODE'] = 'record'
        a.timeout = 24 * 3600                   # no watchdog in the record mode: the player closes the game
    else:
        env['NFS4H_SCRIPT'] = os.path.abspath(a.script) if a.script else os.devnull
        if a.watch:
            env['NFS4H_MODE'] = 'watch'
            a.timeout = 24 * 3600               # no watchdog: the player may go on alone after Esc
    env['NFS4H_TIMEOUT'] = str(a.timeout)
    if a.debug:
        env['NFS4H_DEBUG'] = os.path.join(run_dir, DEBUG_FILE)
        with open(os.path.join(run_dir, DEBUG_EXE), 'w', encoding='utf-8') as f:
            f.write('%s\n%s\n' % (os.path.abspath(a.exe), 'window' if a.window else 'hidden'))
        shutil.copy2(os.path.join(os.path.dirname(a.exe), 'linked.map'), run_dir)    # of this very build
        if a.window:
            env['NFS4H_MODE'] = 'debug'
            a.driver = 'builtin'
        env.setdefault('NFS4H_DEBUG_TOKEN', secrets.token_hex(16))
    if a.det:
        env['NFS4H_DET'] = '1'
        if a.channels:
            env['NFS4H_CHANNELS'] = a.channels
        if a.fine:
            env['NFS4H_WINDOW'] = '1'
        if a.wav:
            env['NFS4H_WAV'] = os.path.abspath(a.wav)
        if a.no_sound:
            env['NFS4H_SOUND'] = '0'
    ini = a.ini
    visible = bool(a.record or a.watch or a.sdl or a.window)
    if IS_LINUX and not visible:
        # no screen and no sound device (H5 of spec R10a): the headless build still creates its hidden window
        env.setdefault('SDL_VIDEO_DRIVER', 'offscreen')
        env.setdefault('SDL_AUDIO_DRIVER', 'dummy')
    if a.driver != 'null':
        # the visible modes draw with the built-in driver anyway: they read the real nfs4.ini, and the SDL build
        # ignores [NFS4] ThrashDriver (spec R04, D1)
        if not visible:
            ini = 'ThrashDriver=%s' % a.driver + (';' + ini if ini else '')
            env.setdefault('SDL3THRASH_VSYNC', '0')
            env.setdefault('SDL3THRASH_SCALE', '1')     # dumps at the mode's size, as the game sees them
            env.setdefault('SDL3THRASH_MSAA', '0')
        env['SDL3THRASH_LOG'] = 'sdl3thrash.log'
        if a.dump:
            if os.path.isdir(a.dump):
                for f in os.listdir(a.dump):
                    if f.startswith('frame_') and f.endswith('.png'):
                        os.remove(os.path.join(a.dump, f))
            env['SDL3THRASH_DUMP'] = os.path.abspath(a.dump)
            env['SDL3THRASH_DUMP_EVERY'] = str(a.dump_every)
    if ini:
        env['NFS4H_INI'] = ini
        if visible and not a.real:
            # NFS4H_INI is read only by the headless runtime: the SDL build (--sdl) reads the sandbox's nfs4.ini, so
            # the overrides go there too (spec A01, review: --ini NoMovies=0 did nothing with --sdl)
            for kv in a.ini.split(';'):
                if '=' in kv:
                    k, v = kv.split('=', 1)
                    set_ini_key(os.path.join(run_dir, 'nfs4.ini'), k.strip(), v.strip())
    t0 = time.time()
    cmd, slow = [exe], 1
    if a.build == 'linux-arm64':
        if not os.path.exists(QEMU):
            sys.exit('no %s: bash tools/linux/arm64_env.sh in the WSL' % QEMU)
        cmd = [QEMU, exe]
        if not visible:
            slow = int(env.setdefault('NFS4H_SLOW', QEMU_SLOW))
    sys.stdout.flush()
    # the standard handles by name: a windowed exe of Windows does not inherit them by itself (--list, spec A13)
    p = subprocess.Popen(cmd + game_args, cwd=a.game, env=env, stdout=sys.stdout, stderr=sys.stdout)
    try:
        # a session of --debug may stay stopped as long as its client wants: the game's own watchdog leaves that out
        rc = p.wait(timeout=None if a.debug else a.timeout * slow + 30)
    except subprocess.TimeoutExpired:
        # the game's own watchdog did not end it either: where every thread is, before the kill
        print('---- thread dump before the kill (pid %d)' % p.pid)
        sys.stdout.flush()
        try:
            dumper = 'thread_dump_gdb.py' if IS_LINUX else 'thread_dump.py'
            subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'debug', dumper), str(p.pid),
                            '--map', os.path.join(os.path.dirname(a.exe), 'linked.map')], timeout=180)
        except (subprocess.TimeoutExpired, OSError) as e:
            print('thread dump failed: %s' % e)
        sys.stdout.flush()
        p.kill()
        rc = 'killed by the runner'
    print('exit code: %s (%.1f s)' % (rc if isinstance(rc, str) else '%d (0x%08x)' % (rc, rc & 0xffffffff),
                                     time.time() - t0))
    trace = os.path.join(a.game, 'nfs4_trace.txt')
    if a.trace and os.path.exists(trace):
        shutil.copy2(trace, a.trace)
        if a.det and not a.real and (a.channels is None or 'F' in a.channels):
            with open(a.trace, 'a', newline='') as f:
                for line in saved_files(a.game, game_dir):
                    f.write(line + '\r\n')
        print('trace: %s' % a.trace)
    if a.record:
        rec = os.path.join(a.game, 'nfs4_record.txt')
        if os.path.exists(rec):
            shutil.copy2(rec, a.record)
            print('recorded script: %s' % a.record)
    base = LLD_BASE                     # the x86-64 base (R09b T12); on Linux the base of the run (a PIE)
    if IS_LINUX:
        base = None
        hlog = os.path.join(a.game, 'nfs4_headless.log')
        if os.path.exists(hlog):
            with open(hlog, errors='replace') as fh:
                m = re.search(r'image base (?:0x)?([0-9a-f]+)', fh.read())
            base = int(m.group(1), 16) if m else None
    syms = map_functions(os.path.join(os.path.dirname(a.exe), 'linked.map'), base) if base is not None else []
    for f in logs:
        path = os.path.join(a.game, f)
        if os.path.exists(path):
            print('---- %s' % f)
            with open(path, errors='replace') as fh:
                for line in fh:
                    sys.stdout.write(symbolize(line, syms) if ' eip ' in line or 'eip=' in line else line)
    return 0 if rc == 0 else 1


def md5_of(path):
    with open(path, 'rb') as f:
        return hashlib.md5(f.read()).hexdigest()


def saved_files(sandbox, game):
    """Channel F of the trace: what the run left in the sandbox's SaveData that differs from what it started with
    (make_sandbox: the snapshot tests/headless/savedata for the part the game writes, the game's own SaveData for the
    rest), one line per file, sorted: 'F <path> <md5> <size>', or 'F <path> deleted'. The SDL builds' own config file
    (SDL_CONFIG, spec A04) stands for config.dat: compared with the snapshot's and written as savedata/config.dat."""
    save = os.path.join(sandbox, 'SaveData')
    game_save = os.path.join(game, 'SaveData')
    snap = snapshot_files()
    have = {p.lower(): p for p in walk_files(save)}
    out = []
    for low, path in have.items():
        cur = os.path.join(save, path)
        if low == SDL_CONFIG.lower() and 'config.dat' in snap:
            low, path = 'config.dat', snap['config.dat'][0]
        if low in snap:
            ref = snap[low][1]
        else:
            ref = os.path.join(game_save, path)
            # the part the game only reads is a copy with the game's date and size: unchanged unless those differ
            if os.path.exists(ref) and os.path.getmtime(ref) == os.path.getmtime(cur) \
                    and os.path.getsize(ref) == os.path.getsize(cur):
                continue
        h = md5_of(cur)
        if os.path.exists(ref) and os.path.getsize(ref) == os.path.getsize(cur) and md5_of(ref) == h:
            continue
        out.append('F %s %s %d' % (path.replace('\\', '/').lower(), h, os.path.getsize(cur)))
    for low, (path, _) in snap.items():
        if low not in have:
            out.append('F %s deleted' % path.replace('\\', '/').lower())
    return sorted(out)


def set_ini_key(path, key, value, section=None):
    """Sets Key=Value in an ini file (keeps its line endings): the first Key= of the file (the [NFS4] section, the
    only one of the game's nfs4.ini), or with section, the one of [section], which is added when missing."""
    with open(path, newline='') as f:
        lines = f.read().splitlines(True)
    nl = '\r\n' if lines and lines[0].endswith('\r\n') else '\n'
    cur = None
    for i, line in enumerate(lines):
        t = line.strip()
        if t.startswith('[') and t.endswith(']'):
            if section is not None and cur is not None and cur.lower() == section.lower():
                lines.insert(i, '%s=%s%s' % (key, value, nl))      # end of [section]: add the key there
                break
            cur = t[1:-1]
            continue
        if section is not None and (cur or '').lower() != section.lower():
            continue
        if line.split('=', 1)[0].strip().lower() == key.lower():
            lines[i] = '%s=%s%s' % (key, value, nl)
            break
    else:
        if lines and not lines[-1].endswith(('\n', '\r')):
            lines[-1] += nl
        if section is not None and (cur or '').lower() != section.lower():
            lines.append('[%s]%s' % (section, nl))
        lines.append('%s=%s%s' % (key, value, nl))
    with open(path, 'w', newline='') as f:
        f.write(''.join(lines))


def symbolize(line, syms, maxoff=0x3000):
    """Appends name+offset to every 8- or 16-digit hex word of a thread dump / fault line that falls in the code."""
    if not syms:
        return line
    addrs = [s[0] for s in syms]

    def name(m):
        v = int(m.group(0), 16)
        i = bisect.bisect_right(addrs, v) - 1
        if v < addrs[0] or i < 0 or v - addrs[i] > maxoff:
            return m.group(0)
        return '%s<%s+%x>' % (m.group(0), syms[i][1], v - addrs[i])
    return re.sub(r'\b(?:[0-9a-f]{16}|[0-9a-f]{8})\b', name, line)


if __name__ == '__main__':
    sys.exit(main())
