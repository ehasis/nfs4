"""Installs the Linux package (tools/linux_pack.py) in the game folder of a Linux machine of the LAN, by ssh with a
key (spec R10b T04, D5): copies the archive with scp to a temporary folder there, opens it, runs its install.py
(the package's checks, the SaveData backup, the install) and then nfs4_sdl.sh --check. It opens no game.

    python -I tools/linux_deploy.py <user@host> <game folder> [--pack build/linux-pack/nfs4-linux-xxxxxxxx.tar.gz]
    python -I tools/linux_deploy.py <user@host> <game folder> --remove   # removes what install.py installed
    python -I tools/linux_deploy.py <user@host> <game folder> --check    # only nfs4_sdl.sh --check and ldd

The package defaults to the newest in build/linux-pack. The game folder is a path of the remote machine (~ works).
Runs on Windows (the OpenSSH of the system) and on Linux.
"""
import argparse
import glob
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SSH_OPTS = ['-o', 'BatchMode=yes', '-o', 'ConnectTimeout=10']


def ssh(host, cmd, check=True):
    print('$ ssh %s %s' % (host, cmd), flush=True)
    r = subprocess.run(['ssh'] + SSH_OPTS + [host, cmd])
    if check and r.returncode != 0:
        sys.exit('linux_deploy: the command failed on %s (code %d)' % (host, r.returncode))
    return r.returncode


def remote_game(game):
    """the game folder as a shell word of the remote side: a leading ~/ stays outside the quotes"""
    if game == '~':
        return '~'
    if game.startswith('~/'):
        return '~/' + shlex.quote(game[2:])
    return shlex.quote(game)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('host')
    ap.add_argument('game')
    ap.add_argument('--pack')
    ap.add_argument('--remove', action='store_true')
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    game = remote_game(a.game)
    if a.check:
        ssh(a.host, '%s/nfs4_sdl.sh --check && ldd %s/nfs4_sdl' % (game, game))
        return 0
    pack = a.pack
    if pack is None:
        packs = sorted(glob.glob(os.path.join(ROOT, 'build', 'linux-pack', 'nfs4-linux-*.tar.gz')), key=os.path.getmtime)
        if not packs:
            sys.exit('linux_deploy: no package in build/linux-pack (python -I tools/linux_pack.py)')
        pack = packs[-1]
    name = os.path.basename(pack)
    top = name[:-len('.tar.gz')]
    tmp = '/tmp/nfs4-deploy'
    ssh(a.host, 'rm -rf %s && mkdir -p %s' % (tmp, tmp))
    print('$ scp %s %s:%s/' % (pack, a.host, tmp), flush=True)
    if subprocess.run(['scp', '-q'] + SSH_OPTS + [pack, '%s:%s/' % (a.host, tmp)]).returncode != 0:
        sys.exit('linux_deploy: scp failed')
    ssh(a.host, 'cd %s && tar xzf %s && cd %s && sha1sum -c --quiet MANIFEST.sha1' % (tmp, name, top))
    if a.remove:
        rc = ssh(a.host, 'python3 %s/%s/install.py %s --remove' % (tmp, top, game), check=False)
    else:
        ssh(a.host, 'python3 %s/%s/install.py %s' % (tmp, top, game))
        rc = ssh(a.host, '%s/nfs4_sdl.sh --check' % game, check=False)
    ssh(a.host, 'rm -rf %s' % tmp, check=False)
    return rc


if __name__ == '__main__':
    sys.exit(main())
