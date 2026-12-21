"""The local settings of a checkout: local.cfg at the root of the repository, not in git (local.cfg.example shows it).

Format: one `key = value` per line; `#` starts a comment. Keys:
    game_dir   the folder of an installed Need for Speed: High Stakes (nfs4.exe, Data/, SaveData/ ...). A Windows
               path (E:/Games/NFS4) is turned into its WSL path (/mnt/e/Games/NFS4) when read on Linux.

    python -I tools/localcfg.py game_dir    # prints a value (exit code 1 if it is not set); the shell scripts use this
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = os.path.join(ROOT, 'local.cfg')
IS_LINUX = sys.platform.startswith('linux')


def read():
    out = {}
    if os.path.isfile(CFG):
        with open(CFG, encoding='utf-8') as f:
            for line in f:
                line = line.split('#', 1)[0].strip()
                if '=' in line:
                    k, v = line.split('=', 1)
                    out[k.strip()] = v.strip().strip('"')
    return out


def get(key, default=None):
    return read().get(key, default)


def native(path):
    """A path of local.cfg as this system sees it (a Windows drive path becomes /mnt/<drive>/... on Linux)."""
    m = re.match(r'^([A-Za-z]):[\\/](.*)$', path)
    if IS_LINUX and m:
        return '/mnt/%s/%s' % (m.group(1).lower(), m.group(2).replace('\\', '/'))
    return path


def game_dir(required=True):
    """The game folder of local.cfg, or None (required: exits with a hint)."""
    v = get('game_dir')
    if v:
        return native(v)
    if required:
        sys.exit('game_dir is not set: copy local.cfg.example to local.cfg at the root of the repository and set '
                 'game_dir to the folder of your Need for Speed: High Stakes installation')
    return None


def game_exe(required=True):
    """nfs4.exe of the game folder, or None."""
    d = game_dir(required)
    return os.path.join(d, 'nfs4.exe') if d else None


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    val = get(sys.argv[1])
    if not val:
        sys.exit(1)
    print(native(val) if sys.argv[1].endswith('_dir') else val)
