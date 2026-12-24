"""Hang watch for the visible game: dumps the threads and kills the game when it freezes.

    python -I tools/debug/hang_watch.py [--name nfs4_sdl.exe,nfs4_sdl_h.exe] [--out build/debug] [--idle 20] [--hung 10]

Windows (the dump by tools/debug/thread_dump.py); triggers, whichever comes first:
  - the game's window is "not responding" (IsHungAppWindow) for --hung seconds;
  - the process uses no CPU for --idle seconds (deadlock);
  - the player presses Ctrl+Alt+F12 (global hotkey; works with the game in full screen).
Linux (spec R10b T01, D8; the dump by tools/debug/thread_dump_gdb.py, with the linked.map next to the exe; --name
defaults to nfs4_sdl,nfs4_sdl_h, the names of /proc/<pid>/comm; --map when the exe is a copy without its map):
  - the heartbeat of the window thread (/dev/shm/nfs4_sdl.<pid>.beat, src/platform/sdl_posix.c) stops for --hung + 5
    seconds (the 5 s IsHungAppWindow waits on Windows before a window counts as hung; spec R10b T05: in the Arch VM
    the event wait of SDL over Wayland stalled 7 and 11 s without a hang);
  - the process uses no CPU for --idle seconds (/proc/<pid>/stat);
  - the player presses Enter in this terminal (Wayland has no global hotkey).
The dump goes to <out>/hang-<date>-<time>.txt (default build/debug of the repository, outside git: a dump that becomes
the evidence of a note is copied to notes/debug by hand). Ends when the game ends.
--pid <n>: that process, when several games run. A game stopped by the debugging channel (spec A14) uses no CPU: while
nfs4_debug_hold.txt is in the folder of its executable, that is not a hang.
"""
import argparse, ctypes, datetime, os, subprocess, sys, time

if os.name == 'nt':
    import ctypes.wintypes as W
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    u = ctypes.WinDLL('user32', use_last_error=True)
    k.OpenProcess.restype = W.HANDLE
    k.CreateToolhelp32Snapshot.restype = W.HANDLE

    class PE(ctypes.Structure):
        _fields_ = [('dwSize', W.DWORD), ('cntUsage', W.DWORD), ('th32ProcessID', W.DWORD), ('th32DefaultHeapID', ctypes.c_void_p),
                    ('th32ModuleID', W.DWORD), ('cntThreads', W.DWORD), ('th32ParentProcessID', W.DWORD),
                    ('pcPriClassBase', W.LONG), ('dwFlags', W.DWORD), ('szExeFile', ctypes.c_char * 260)]


def find_pid(names):
    snap = k.CreateToolhelp32Snapshot(2, 0)
    pe = PE(); pe.dwSize = ctypes.sizeof(PE)
    ok = k.Process32First(snap, ctypes.byref(pe))
    pid = None
    while ok:
        if pe.szExeFile.decode('mbcs', 'replace').lower() in names:
            pid = pe.th32ProcessID
        ok = k.Process32Next(snap, ctypes.byref(pe))
    k.CloseHandle(snap)
    return pid


def exe_dir(ph):
    buf, n = ctypes.create_unicode_buffer(32768), W.DWORD(32768)
    return os.path.dirname(buf.value) if k.QueryFullProcessImageNameW(ph, 0, buf, ctypes.byref(n)) else None


def held(folder):
    """the debugging channel of the headless build has the game stopped (src/headless/headless.c, hl_hold)"""
    return folder is not None and os.path.exists(os.path.join(folder, 'nfs4_debug_hold.txt'))


def windows_of(pid):
    out = []
    PROC = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

    def cb(h, _):
        p = W.DWORD()
        u.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and u.IsWindowVisible(h):
            out.append(h)
        return True
    u.EnumWindows(PROC(cb), 0)
    return out


def cpu_time(ph):
    c, e, kt, ut = W.FILETIME(), W.FILETIME(), W.FILETIME(), W.FILETIME()
    k.GetProcessTimes(ph, ctypes.byref(c), ctypes.byref(e), ctypes.byref(kt), ctypes.byref(ut))
    f = lambda t: (t.dwHighDateTime << 32) | t.dwLowDateTime
    return f(kt) + f(ut)


# ---- Linux (spec R10b T01, D8) ----

LX_HUNG_GRACE = 5           # seconds before the heartbeat counts as stopped, as IsHungAppWindow (spec R10b T05)

def lx_find_pid(names):
    """the newest live process whose comm (the first 15 bytes of the exe's name) is in names"""
    best = None
    for d in os.listdir('/proc'):
        if not d.isdigit() or int(d) == os.getpid():
            continue
        try:
            with open('/proc/%s/comm' % d) as f:
                comm = f.read().strip()
        except OSError:
            continue
        if comm.lower() in names and lx_state(int(d)) not in (None, 'Z', 'X'):
            best = max(best or 0, int(d))
    return best


def lx_stat(pid):
    """the fields of /proc/<pid>/stat after the name: [state, ppid, ...], or None when it is gone"""
    try:
        with open('/proc/%d/stat' % pid) as f:
            return f.read().rsplit(')', 1)[1].split()
    except (OSError, IndexError):
        return None


def lx_state(pid):
    st = lx_stat(pid)
    return st[0] if st else None


def lx_cpu(pid):
    st = lx_stat(pid)
    return int(st[11]) + int(st[12]) if st else None     # utime + stime (fields 14 and 15)


def lx_beat(path):
    try:
        with open(path, 'rb') as f:
            b = f.read(8)
        return int.from_bytes(b, 'little') if len(b) == 8 else None
    except OSError:
        return None


def lx_enter():
    """the player pressed Enter in this terminal (only when stdin is one)"""
    import select
    if not sys.stdin.isatty():
        return False
    r, _, _ = select.select([sys.stdin], [], [], 0)
    if r:
        sys.stdin.readline()
        return True
    return False


def lx_main(a):
    import signal
    names = [n.strip().lower()[:15] for n in a.name.split(',')]
    t0 = time.time()
    pid = a.pid
    while pid is None and time.time() - t0 < a.wait:
        pid = lx_find_pid(names)
        if pid is None:
            time.sleep(0.5)
    if pid is None:
        sys.exit('hang_watch: %s did not start' % a.name)
    beat_path = '/dev/shm/nfs4_sdl.%d.beat' % pid
    print('hang_watch: pid %d; Enter here dumps and kills' % pid, flush=True)
    try:
        folder = os.path.dirname(os.readlink('/proc/%d/exe' % pid))
    except OSError:
        folder = None
    last_cpu, last_change = lx_cpu(pid), time.time()
    last_beat, beat_change = None, time.time()
    reason = None
    while lx_state(pid) not in (None, 'Z', 'X'):
        time.sleep(0.25)
        now = time.time()
        if lx_enter():
            reason = 'Enter do jogador'
        c = lx_cpu(pid)
        if c is None:
            break
        if c != last_cpu or held(folder):
            last_cpu, last_change = c, now
        elif now - last_change >= a.idle:
            reason = 'sem CPU por %.0f s' % (now - last_change)
        b = lx_beat(beat_path)
        if b is None or b != last_beat:
            last_beat, beat_change = b, now
        elif now - beat_change >= a.hung + LX_HUNG_GRACE:
            reason = 'event loop stalled for %.0f s' % (now - beat_change)
        if reason:
            break
    if not reason:
        print('hang_watch: the game ended', flush=True)
        return
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(a.out, 'hang-%s.txt' % datetime.datetime.now().strftime('%Y-%m-%d-%H%M%S'))
    dump = os.path.join(os.path.dirname(os.path.abspath(__file__)), "thread_dump_gdb.py")
    cmd = [sys.executable, "-I", dump, str(pid)] + (['--map', a.map] if a.map else [])
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    with open(path, 'w', newline='') as f:
        f.write('# hang %s, pid %d, motivo: %s\n' % (a.name, pid, reason))
        f.write(r.stdout)
        if r.stderr:
            f.write('\n# stderr\n' + r.stderr)
    try:
        os.kill(pid, signal.SIGKILL)
    except OSError:
        pass
    try:
        os.unlink(beat_path)                # the game's _exit did not run
    except OSError:
        pass
    print('hang_watch: %s -> %s (game killed)' % (reason, path), flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--name', default='nfs4_sdl.exe,nfs4_sdl_h.exe' if os.name == 'nt'
                    else 'nfs4_sdl,nfs4_sdl_h', help='process names, comma separated')
    ap.add_argument('--pid', type=int, default=None, help='the process, instead of a name')
    ap.add_argument('--out', default=os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                                                  'build', 'debug'))
    ap.add_argument('--idle', type=float, default=20)
    ap.add_argument('--hung', type=float, default=10)
    ap.add_argument('--wait', type=float, default=120, help='seconds to wait for the game to start')
    ap.add_argument('--map', default=None, help='Linux: the linked.map of the exe (default: the one next to it; '
                    'a sandbox copy has none: build/linux-sdl/linked.map)')
    a = ap.parse_args()
    if os.name != 'nt':
        return lx_main(a)

    t0 = time.time()
    pid = a.pid
    while pid is None and time.time() - t0 < a.wait:
        pid = find_pid([n.strip().lower() for n in a.name.split(',')])
        if pid is None:
            time.sleep(0.5)
    if pid is None:
        sys.exit('hang_watch: %s did not start' % a.name)
    ph = k.OpenProcess(0x1000 | 0x0001 | 0x00100000, False, pid)   # query limited, terminate, synchronize
    print('hang_watch: pid %d; Ctrl+Alt+F12 dumps and kills' % pid, flush=True)
    HOTKEY = 0x7a5e
    if not u.RegisterHotKey(None, HOTKEY, 0x0001 | 0x0002 | 0x4000, 0x7b):   # alt|ctrl|norepeat, F12
        print('hang_watch: Ctrl+Alt+F12 not available (%d)' % ctypes.get_last_error(), flush=True)

    folder = exe_dir(ph)
    last_cpu, last_change, hung_since = cpu_time(ph), time.time(), None
    reason = None
    msg = W.MSG()
    while k.WaitForSingleObject(ph, 250) == 0x102:        # WAIT_TIMEOUT: still running
        while u.PeekMessageW(ctypes.byref(msg), None, 0, 0, 1):
            if msg.message == 0x0312 and msg.wParam == HOTKEY:
                reason = 'Ctrl+Alt+F12 do jogador'
        now = time.time()
        c = cpu_time(ph)
        if c != last_cpu or held(folder):
            last_cpu, last_change = c, now
        elif now - last_change >= a.idle:
            reason = 'sem CPU por %.0f s' % (now - last_change)
        wins = windows_of(pid)
        if wins and any(u.IsHungAppWindow(h) for h in wins):
            hung_since = hung_since or now
            if now - hung_since >= a.hung:
                reason = 'janela sem resposta por %.0f s' % (now - hung_since)
        else:
            hung_since = None
        if reason:
            break
    if not reason:
        print('hang_watch: the game ended', flush=True)
        return
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(a.out, 'hang-%s.txt' % datetime.datetime.now().strftime('%Y-%m-%d-%H%M%S'))
    dump = os.path.join(os.path.dirname(os.path.abspath(__file__)), "thread_dump.py")
    r = subprocess.run([sys.executable, "-I", dump, str(pid)], capture_output=True, text=True)
    with open(path, 'w', newline='') as f:
        f.write('# hang %s, pid %d, motivo: %s\n' % (a.name, pid, reason))
        f.write(r.stdout)
        if r.stderr:
            f.write('\n# stderr\n' + r.stderr)
    k.TerminateProcess(ph, 0xdead)
    print('hang_watch: %s -> %s (game killed)' % (reason, path), flush=True)


if __name__ == '__main__':
    main()
