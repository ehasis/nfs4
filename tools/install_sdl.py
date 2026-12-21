"""Installs the SDL build in the game folder, next to the original (spec R05, D5/D6): build/sdl/nfs4_static.exe
as <game>/nfs4_sdl.exe, and its SDL3.dll. It builds nothing (bash tools/build.sh first). nfs4.exe and the
other files of the folder are not touched. The build is the Clang one since spec R08c (until then Open Watcom's,
and the Clang one by --build clang from build/clang-sdl); --build gcc installs the GCC build, build/gcc-sdl
(GCC=1 bash tools/build.sh first), under the same names. Since spec R09c both are x86-64, with the SDL3.dll of 64
bits from the build folder (until then i686: the tag i686-final). The folder holds one SDL build at a time, and the
manifest lets one replace the other.

Before every install (and with --backup-only) the part of the player's SaveData the game writes is copied to
backups/savedata/<date-time>/ (at the root, outside build/ and the git, since 2026-12-20): everything but the add-on car data in CARS (only the CARS/*/car.FEC the game
rewrites are kept), the same split as the sandbox's snapshot (tools/headless_run.py, make_sandbox).

What it installed goes into <game>/nfs4_sdl.install (name and SHA-1 per file). --remove deletes those files only, and
only while their SHA-1 is still the one written there; a file that changed is kept and reported.

    python -I tools/install_sdl.py                  # backup + install
    python -I tools/install_sdl.py --backup-only    # backup only
    python -I tools/install_sdl.py --remove         # remove what was installed
    python -I tools/install_sdl.py --game <folder>  # another folder (a test copy: nfs4.ini and SaveData)
    python -I tools/install_sdl.py --build clang    # the Clang build
    python -I tools/install_sdl.py --dry-run        # what would be installed; no backup, nothing copied
"""
import argparse
import hashlib
import json
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import localcfg  # noqa: E402

GAME = localcfg.game_dir(required=False)      # game_dir of local.cfg
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILDS = {'clang': (os.path.join(ROOT, 'build', 'sdl'), 'bash tools/build.sh'),
          'gcc': (os.path.join(ROOT, 'build', 'gcc-sdl'), 'GCC=1 bash tools/build.sh')}     # spec R08c, D38
BACKUPS = os.path.join(ROOT, 'backups', 'savedata')
MANIFEST = 'nfs4_sdl.install'
FILES = [('nfs4_static.exe', 'nfs4_sdl.exe'), ('SDL3.dll', 'SDL3.dll')]     # build file -> name in the game folder


def sha1(path):
    h = hashlib.sha1()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def written_by_game(rel):
    """1 for the SaveData files the game may write: all but the add-on car data (CARS/<car>/* except car.FEC)."""
    parts = rel.replace('\\', '/').split('/')
    return not (parts[0].lower() == 'cars' and parts[-1].lower() != 'car.fec')


def backup(game):
    save = os.path.join(game, 'SaveData')
    if not os.path.isdir(save):
        sys.exit('no SaveData in %s' % game)
    dst = stamp = os.path.join(BACKUPS, time.strftime('%Y%m%d-%H%M%S'))
    n = 1
    while os.path.exists(dst):              # two backups in the same second
        n += 1
        dst = '%s-%d' % (stamp, n)
    n = size = 0
    for d, _, files in os.walk(save):
        for f in files:
            src = os.path.join(d, f)
            rel = os.path.relpath(src, save)
            if not written_by_game(rel):
                continue
            out = os.path.join(dst, rel)
            os.makedirs(os.path.dirname(out), exist_ok=True)
            shutil.copy2(src, out)
            n += 1
            size += os.path.getsize(src)
    print('backup: %d files, %.1f MB -> %s' % (n, size / 1e6, dst))
    return dst


def load_manifest(game):
    path = os.path.join(game, MANIFEST)
    if not os.path.exists(path):
        return None
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def install(game, build, dry_run=False):
    bdir, cmd = BUILDS[build]
    for src, _ in FILES:
        if not os.path.exists(os.path.join(bdir, src)):
            sys.exit('%s missing: %s first' % (os.path.join(bdir, src), cmd))
    old = load_manifest(game) or {}
    # a file of the same name that this tool did not install (or that changed since) is not overwritten
    for _, dst in FILES:
        path = os.path.join(game, dst)
        if os.path.exists(path) and old.get(dst) != sha1(path):
            sys.exit('%s is there and was not installed by this tool (or changed since): not overwriting it' % path)
    if dry_run:
        for src, dst in FILES:
            print('would install (%s build): %s (%s) -> %s' % (build, os.path.join(bdir, src),
                                                              sha1(os.path.join(bdir, src))[:12], os.path.join(game, dst)))
        return
    backup(game)
    manifest = {}
    for src, dst in FILES:
        path = os.path.join(game, dst)
        try:
            shutil.copy2(os.path.join(bdir, src), path)
        except PermissionError:
            sys.exit('%s is in use (is the game running?)' % path)
        manifest[dst] = sha1(path)
        print('installed (%s build): %s (%s)' % (build, path, manifest[dst][:12]))
    with open(os.path.join(game, MANIFEST), 'w', encoding='utf-8', newline='') as f:
        json.dump(manifest, f, indent=1)
        f.write('\n')


def remove(game):
    manifest = load_manifest(game)
    if manifest is None:
        sys.exit('nothing installed in %s (no %s)' % (game, MANIFEST))
    kept = {}
    for dst, digest in manifest.items():
        path = os.path.join(game, dst)
        if not os.path.exists(path):
            print('already gone: %s' % path)
        elif sha1(path) != digest:
            print('changed since the install, kept: %s' % path)
            kept[dst] = digest
        else:
            try:
                os.remove(path)
            except PermissionError:
                print('in use, kept: %s' % path)
                kept[dst] = digest
                continue
            print('removed: %s' % path)
    if kept:
        with open(os.path.join(game, MANIFEST), 'w', encoding='utf-8', newline='') as f:
            json.dump(kept, f, indent=1)
            f.write('\n')
        sys.exit(1)
    os.remove(os.path.join(game, MANIFEST))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--game', default=GAME, help='the game folder (default: %(default)s)')
    ap.add_argument('--build', choices=sorted(BUILDS), default='clang',
                    help='the build to install: clang (build/sdl) or gcc (build/gcc-sdl) (default: %(default)s)')
    ap.add_argument('--dry-run', action='store_true', help='show what would be installed; no backup, nothing copied')
    g = ap.add_mutually_exclusive_group()
    g.add_argument('--backup-only', action='store_true', help='copy the SaveData the game writes, install nothing')
    g.add_argument('--remove', action='store_true', help='remove the files this tool installed')
    a = ap.parse_args()
    if a.game is None:
        localcfg.game_dir()                   # exits with the hint
    if not os.path.isdir(a.game):
        sys.exit('no folder %s' % a.game)
    if a.remove:
        remove(a.game)
    elif a.backup_only:
        backup(a.game)
    else:
        install(a.game, a.build, a.dry_run)


if __name__ == '__main__':
    main()
