"""Thread dump of a running game on Linux (spec R10a D19), the pair of thread_dump.py: gdb attaches, prints the
registers and the backtrace of every thread, and detaches; the addresses inside the exe get name+offset from the lld
map of the build (the exe is stripped and a PIE: the load base comes from /proc/<pid>/maps).

    python3 -I tools/debug/thread_dump_gdb.py <pid> [--map build/linux-headless-sdl/linked.map]

The headless exe allows any process of the user to attach (prctl PR_SET_PTRACER, headless.c), so this works with
the kernel.yama.ptrace_scope 1 of Ubuntu. The map defaults to the linked.map next to the running exe.
"""
import argparse
import bisect
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # the Linux package: pe_image.py next to it (R10b)
from pe_image import map_functions  # noqa: E402


def exe_base(pid):
    """(path of the exe, its load base): the lowest mapping of /proc/<pid>/exe in /proc/<pid>/maps"""
    exe = os.readlink('/proc/%d/exe' % pid)
    base = None
    with open('/proc/%d/maps' % pid) as f:
        for line in f:
            parts = line.split(None, 5)
            if len(parts) == 6 and parts[5].strip() == exe:
                lo = int(parts[0].split('-')[0], 16) - int(parts[2], 16)
                base = lo if base is None else min(base, lo)
    return exe, base


def namer(syms, maxoff=0x3000):
    addrs = [s[0] for s in syms]

    def name(m):
        v = int(m.group(1), 16)
        i = bisect.bisect_right(addrs, v) - 1
        if i < 0 or v - addrs[i] > maxoff:
            return m.group(0)
        return '%s<%s+%x>' % (m.group(0), syms[i][1], v - addrs[i])
    return name


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pid', type=int)
    ap.add_argument('--map', default=None)
    ap.add_argument('--depth', type=int, default=24, help='frames per thread')
    a = ap.parse_args()
    exe, base = exe_base(a.pid)
    mp = a.map or os.path.join(os.path.dirname(exe), 'linked.map')
    syms = map_functions(mp, base) if base is not None and os.path.exists(mp) else []
    print('pid %d: %s, base %s, %d symbols from %s' % (a.pid, exe, hex(base) if base is not None else '?', len(syms),
                                                        mp if syms else '(no map)'))
    cmd = ['gdb', '-p', str(a.pid), '-batch', '-nx', '-q',
           '-ex', 'set pagination off', '-ex', 'set print thread-events off',
           '-ex', 'info threads',
           '-ex', 'thread apply all -- info registers rip rsp',
           '-ex', 'thread apply all -- bt %d' % a.depth]
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=120)
    name = namer(syms) if syms else None
    for line in (r.stdout + r.stderr).splitlines():
        if name:
            line = re.sub(r'0x([0-9a-f]{6,16})\b', name, line)
        print(line)
    return r.returncode


if __name__ == '__main__':
    sys.exit(main())
