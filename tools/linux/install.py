"""Installs the Linux package (spec R10b T04, D9) in a game folder of Linux, from the opened package
(tools/linux_pack.py): the pair of tools/install_sdl.py of Windows. It runs on the target machine, with the
python3 of the system.

    python3 install.py <game folder>            # checks the package, backs up the SaveData, installs
    python3 install.py <game folder> --remove   # removes what it installed (only the files still unchanged)
    python3 install.py --verify                 # only checks the package against its MANIFEST.sha1

The package's files go into the game folder under the names of FILES; nfs4.exe and the game's own files are not
touched. What it installed goes into <game>/nfs4_sdl.install (name and SHA-1 per file), as on Windows. The backup of
the SaveData (the part the game writes: all but the add-on car data in CARS) is a .tar.gz in
~/nfs4hs-backups/savedata-<date-time>.tar.gz.
"""
import argparse
import hashlib
import json
import os
import shutil
import stat
import sys
import tarfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = 'nfs4_sdl.install'
# package file -> name in the game folder (the executable ones get the x bit)
FILES = [('nfs4_sdl', 'nfs4_sdl', True), ('nfs4_sdl.sh', 'nfs4_sdl.sh', True), ('nfs4_sdl.map', 'nfs4_sdl.map', False),
         ('README.txt', 'nfs4_sdl.README.txt', False),
         ('debug/hang_watch.py', 'debug/hang_watch.py', False),
         ('debug/thread_dump_gdb.py', 'debug/thread_dump_gdb.py', False),
         ('debug/pe_image.py', 'debug/pe_image.py', False)]
BACKUPS = os.path.expanduser('~/nfs4hs-backups')


def sha1(path):
    h = hashlib.sha1()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def verify():
    """the package against MANIFEST.sha1 ('<sha1>  <path>' per line); exits on a difference"""
    bad = 0
    with open(os.path.join(HERE, 'MANIFEST.sha1')) as f:
        for line in f:
            want, rel = line.rstrip('\n').split('  ', 1)
            p = os.path.join(HERE, rel)
            got = sha1(p) if os.path.exists(p) else 'missing'
            if got != want:
                print('package: %s is %s, the manifest says %s' % (rel, got, want))
                bad += 1
    if bad:
        sys.exit('package: %d file(s) differ from the manifest' % bad)
    print('package: all files match MANIFEST.sha1')


def written_by_game(rel):
    parts = rel.replace('\\', '/').split('/')
    return not (parts[0].lower() == 'cars' and parts[-1].lower() != 'car.fec')


def backup(game):
    save = os.path.join(game, 'SaveData')
    if not os.path.isdir(save):
        sys.exit('no SaveData in %s' % game)
    os.makedirs(BACKUPS, exist_ok=True)
    dst = os.path.join(BACKUPS, 'savedata-%s.tar.gz' % time.strftime('%Y%m%d-%H%M%S'))
    n = 0
    with tarfile.open(dst, 'w:gz') as t:
        for d, _, names in os.walk(save):
            for name in names:
                p = os.path.join(d, name)
                rel = os.path.relpath(p, save)
                if written_by_game(rel):
                    t.add(p, arcname=os.path.join('SaveData', rel))
                    n += 1
    print('backup: %d files of SaveData in %s' % (n, dst))


def read_manifest(game):
    p = os.path.join(game, MANIFEST)
    if not os.path.exists(p):
        return None
    with open(p) as f:
        return json.load(f)


def remove(game):
    m = read_manifest(game)
    if m is None:
        print('remove: nothing installed (no %s)' % MANIFEST)
        return 0
    kept = 0
    for name, digest in m['files'].items():
        p = os.path.join(game, name)
        if not os.path.exists(p):
            continue
        if sha1(p) != digest:
            print('remove: %s changed since the install: kept' % name)
            kept += 1
            continue
        os.remove(p)
        print('remove: %s' % name)
    d = os.path.join(game, 'debug')
    if os.path.isdir(d) and not os.listdir(d):
        os.rmdir(d)
    if kept == 0:
        os.remove(os.path.join(game, MANIFEST))
    return 1 if kept else 0


def install(game):
    verify()
    old = read_manifest(game)
    for _, name, _ in FILES:
        p = os.path.join(game, name)
        if os.path.exists(p) and (old is None or name not in old['files']):
            sys.exit('install: %s is already there and was not installed by this tool: nothing done' % p)
    backup(game)
    files = {}
    for src, name, exe in FILES:
        dst = os.path.join(game, name)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(os.path.join(HERE, src), dst)
        if exe:
            os.chmod(dst, os.stat(dst).st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
        files[name] = sha1(dst)
        print('install: %s' % name)
    with open(os.path.join(game, MANIFEST), 'w', newline='') as f:
        json.dump({'package': os.path.basename(HERE), 'time': time.strftime('%Y-%m-%d %H:%M:%S'),
                   'files': files}, f, indent=1)
        f.write('\n')
    print('install: done; open with %s/nfs4_sdl.sh' % game)
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('game', nargs='?')
    ap.add_argument('--remove', action='store_true')
    ap.add_argument('--verify', action='store_true')
    a = ap.parse_args()
    if a.verify:
        verify()
        return 0
    if not a.game:
        ap.error('the game folder is needed')
    game = os.path.abspath(os.path.expanduser(a.game))
    if not os.path.isfile(os.path.join(game, 'nfs4.ini')):
        sys.exit('%s is not the game folder (no nfs4.ini)' % game)
    return remove(game) if a.remove else install(game)


if __name__ == '__main__':
    sys.exit(main())
