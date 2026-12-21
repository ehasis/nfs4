"""The Linux side of the tools (spec R10a D19): the Linux build runs in the WSL (Ubuntu), and a tool started on Windows
for a Linux build hands its whole command over to the same tool there, with the Python of the WSL.

    IS_LINUX                 the tool runs on Linux
    win_to_wsl(path)         D:\\x\\y -> /mnt/d/x/y (other paths unchanged)
    forward(script, argv)    runs `python3 -I <script> <argv>` in the WSL, in the current folder, and returns its exit
                             code; Windows paths among the arguments become WSL paths, and the variables of the run
                             (FORWARD_ENV) go along

The distribution is Ubuntu (NFS4_WSL_DISTRO overrides it). The git stays on Windows (D9).
"""
import os
import re
import subprocess
import sys

IS_LINUX = sys.platform.startswith('linux')
DISTRO = os.environ.get('NFS4_WSL_DISTRO', 'Ubuntu')
# the variables of a run that go to the WSL: those of the headless runtime, of the null driver and of SDL (not the
# NFS4_* of tools/toolenv.sh: those are Windows paths of the toolchain), and those of Mesa (the GPU of the WSLg, spec
# R10b T02: GALLIUM_DRIVER=d3d12, and MESA_D3D12_DEFAULT_ADAPTER_NAME chooses the card)
FORWARD_ENV = ('NFS4H_', 'NFS4SDL_', 'NULLTHRASH_', 'SDL3THRASH_', 'SDL_', 'GALLIUM_', 'MESA_', 'LIBGL_')
WIN_ABS = re.compile(r'^([A-Za-z]):[\\/]')


def win_to_wsl(path):
    m = WIN_ABS.match(path)
    if not m:
        return path
    return '/mnt/%s/%s' % (m.group(1).lower(), path[3:].replace('\\', '/'))


def forward(script, argv):
    """python3 -I <script> <argv> in the WSL; a '--opt=C:\\path' argument is converted too."""
    args = []
    for a in argv:
        if a.startswith('-') and '=' in a:
            k, v = a.split('=', 1)
            args.append(k + '=' + win_to_wsl(v))
        else:
            args.append(win_to_wsl(a))
    env = ['%s=%s' % (k, v) for k, v in sorted(os.environ.items()) if k.startswith(FORWARD_ENV)]
    cmd = ['wsl', '-d', DISTRO, '--cd', os.getcwd(), '--exec', 'env'] + env + \
          ['python3', '-I', win_to_wsl(os.path.abspath(script))] + args
    sys.stdout.flush()
    return subprocess.run(cmd).returncode
