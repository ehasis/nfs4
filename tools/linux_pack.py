"""The Linux package (spec R10b T04, D2): the product of Linux (build/linux-sdl/nfs4_static, the Clang build, D11)
with what a Linux machine needs to install and open it, in build/linux-pack/nfs4-linux-<SHA-1 of the exe, 8>.tar.gz.
It builds nothing (LINUX=1 bash tools/build.sh first).

    python3 -I tools/linux_pack.py      # in the WSL
    python -I tools/linux_pack.py       # on Windows: the same, in the WSL (tools/wsl.py)

Inside, under nfs4-linux-<sha>/: nfs4_sdl (the exe), nfs4_sdl.map (its linked.map), nfs4_sdl.sh, README.txt,
install.py (tools/linux), debug/ (hang_watch.py, thread_dump_gdb.py, pe_image.py) and MANIFEST.sha1 (one
'<sha1>  <path>' per file, as sha1sum writes it). The archive is reproducible: fixed dates, owner and order.
"""
import gzip
import hashlib
import io
import os
import sys
import tarfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wsl import IS_LINUX, forward  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = os.path.join(ROOT, 'tools')
# path in the package -> source, executable
FILES = [('nfs4_sdl', os.path.join(ROOT, 'build', 'linux-sdl', 'nfs4_static'), True),
         ('nfs4_sdl.map', os.path.join(ROOT, 'build', 'linux-sdl', 'linked.map'), False),
         ('nfs4_sdl.sh', os.path.join(T, 'linux', 'nfs4_sdl.sh'), True),
         ('README.txt', os.path.join(T, 'linux', 'README.txt'), False),
         ('install.py', os.path.join(T, 'linux', 'install.py'), False),
         ('debug/hang_watch.py', os.path.join(T, 'debug', 'hang_watch.py'), False),
         ('debug/thread_dump_gdb.py', os.path.join(T, 'debug', 'thread_dump_gdb.py'), False),
         ('debug/pe_image.py', os.path.join(T, 'pe_image.py'), False)]
OUT = os.path.join(ROOT, 'build', 'linux-pack')
MTIME = 1700000000                              # fixed: the same files give the same archive


def info(name, size, exe):
    ti = tarfile.TarInfo(name)
    ti.size = size
    ti.mtime = MTIME
    ti.mode = 0o755 if exe else 0o644
    ti.uid = ti.gid = 0
    ti.uname = ti.gname = 'root'
    return ti


def main():
    if not IS_LINUX:
        return forward(__file__, sys.argv[1:])
    data = {}
    for rel, src, exe in FILES:
        if not os.path.exists(src):
            sys.exit('linux_pack: missing %s (LINUX=1 bash tools/build.sh?)' % src)
        with open(src, 'rb') as f:
            data[rel] = f.read()
    tag = hashlib.sha1(data['nfs4_sdl']).hexdigest()[:8]
    top = 'nfs4-linux-%s' % tag
    manifest = ''.join('%s  %s\n' % (hashlib.sha1(data[rel]).hexdigest(), rel) for rel, _, _ in FILES).encode()
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, top + '.tar.gz')
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode='w', format=tarfile.USTAR_FORMAT) as t:
        for d in (top, top + '/debug'):
            ti = info(d, 0, True)
            ti.type = tarfile.DIRTYPE
            t.addfile(ti)
        for rel, _, exe in FILES:
            t.addfile(info(top + '/' + rel, len(data[rel]), exe), io.BytesIO(data[rel]))
        t.addfile(info(top + '/MANIFEST.sha1', len(manifest), False), io.BytesIO(manifest))
    with open(path, 'wb') as f:
        with gzip.GzipFile(filename='', mode='wb', fileobj=f, mtime=0) as g:
            g.write(raw.getvalue())
    with open(path, 'rb') as f:
        digest = hashlib.sha1(f.read()).hexdigest()
    print('linux_pack: %s (%d files, %d bytes, sha1 %s)' % (os.path.relpath(path, ROOT), len(FILES) + 1,
                                                           os.path.getsize(path), digest))
    print(manifest.decode(), end='')
    return 0


if __name__ == '__main__':
    sys.exit(main())
