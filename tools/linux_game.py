"""The copy of the game for the Linux runs (spec R10a D5): the game folder of Windows (seen from the WSL as
/mnt/e/...) copied to the ext4 of the WSL (~/nfs4hs), where names are case-sensitive as on any Linux. The headless
runs (tools/headless_run.py --build linux) make their sandbox from it (~/nfs4hs-sandbox, symbolic links to its
folders) and never write to it: its files and folders are read-only.

    python3 -I tools/linux_game.py            # makes or refreshes ~/nfs4hs (only what changed: size and date)
    python3 -I tools/linux_game.py --check    # only lists what differs; exit code 1 if anything does
    python -I tools/linux_game.py             # on Windows: the same, in the WSL

Left out: our exes and logs (they are not the game's: *.exe, *.log, the scripts the record mode writes). What the copy
has and the game folder no longer has is removed.
"""
import argparse
import os
import shutil
import stat
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wsl import IS_LINUX, forward  # noqa: E402
import localcfg  # noqa: E402

GAME = localcfg.game_dir(required=False)      # game_dir of local.cfg, as the WSL sees it
COPY = os.path.expanduser('~/nfs4hs')
SKIP_EXT = ('.exe', '.log')
SKIP = {'nfs4_record.txt', 'nfs4_trace.txt', 'nfs4_sdl.install'}


def wanted(name):
    low = name.lower()
    return not low.endswith(SKIP_EXT) and low not in SKIP


def tree(top):
    """{relative path: (is_dir, size, mtime)} of everything under top that the copy takes"""
    out = {}
    for d, dirs, files in os.walk(top):
        rel = os.path.relpath(d, top)
        if d == top:
            dirs[:] = [x for x in dirs if wanted(x)]
            files = [x for x in files if wanted(x)]
        for x in dirs:
            out[os.path.normpath(os.path.join(rel, x))] = (True, 0, 0)
        for x in files:
            st = os.stat(os.path.join(d, x))
            out[os.path.normpath(os.path.join(rel, x))] = (False, st.st_size, int(st.st_mtime))
    return out


def writable(path, on):
    """the folder (to change what is in it) or the file, writable or read-only"""
    mode = os.lstat(path).st_mode
    w = stat.S_IWUSR
    os.chmod(path, (mode | w) if on else (mode & ~(stat.S_IWUSR | stat.S_IWGRP | stat.S_IWOTH)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true', help='only list what differs (exit code 1 if anything does)')
    ap.add_argument('--game', default=GAME)
    ap.add_argument('--copy', default=COPY)
    a = ap.parse_args()
    if a.game is None:
        localcfg.game_dir()                   # exits with the hint
    if not os.path.isdir(a.game):
        sys.exit('no game folder %s' % a.game)
    src = tree(a.game)
    dst = tree(a.copy) if os.path.isdir(a.copy) else {}
    new = sorted(p for p, v in src.items() if p not in dst or (not v[0] and dst[p] != v) or dst[p][0] != v[0])
    gone = sorted((p for p in dst if p not in src), reverse=True)        # the deepest first
    if a.check:
        for p in new:
            print('differs: %s' % p)
        for p in gone:
            print('extra:   %s' % p)
        print('%s: %d to copy, %d to remove' % (a.copy, len(new), len(gone)))
        return 1 if new or gone else 0

    os.makedirs(a.copy, exist_ok=True)
    for d, dirs, _ in os.walk(a.copy):              # everything writable while it changes
        writable(d, True)
    for p in gone:
        path = os.path.join(a.copy, p)
        if os.path.isdir(path) and not os.path.islink(path):
            shutil.rmtree(path)
        elif os.path.lexists(path):
            writable(path, True)
            os.remove(path)
    size = 0
    for p in new:
        s, d = os.path.join(a.game, p), os.path.join(a.copy, p)
        if src[p][0]:
            if os.path.lexists(d) and not os.path.isdir(d):
                writable(d, True)
                os.remove(d)
            os.makedirs(d, exist_ok=True)
            continue
        if os.path.isdir(d):
            shutil.rmtree(d)
        elif os.path.lexists(d):
            writable(d, True)
            os.remove(d)
        shutil.copy2(s, d)                          # the date goes with it: the next run compares it
        size += src[p][1]
    for d, dirs, files in os.walk(a.copy, topdown=False):      # read-only again: the runs never write to it
        for x in files:
            writable(os.path.join(d, x), False)
        writable(d, False)
    print('%s: %d copied (%.1f MB), %d removed, %d entries in all' % (a.copy, sum(not src[p][0] for p in new),
                                                                      size / 1e6, len(gone), len(src)))
    return 0


if __name__ == '__main__':
    if not IS_LINUX:
        sys.exit(forward(__file__, sys.argv[1:]))
    sys.exit(main())
