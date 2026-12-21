Need for Speed: High Stakes, recompiled, for Linux x86-64
=========================================================

This package holds the game recompiled from the decompiled code (the nfs4 project) for 64-bit Linux. It uses the
files of the original game: you need the game folder installed (the Windows one, with the Modern Patch).

What the package holds
----------------------
  nfs4_sdl            the game (a Linux executable, built on Ubuntu 26.04 with Clang)
  nfs4_sdl.map        the map of the executable, so that the hang dumps have function names
  nfs4_sdl.sh         the start script: checks the dependencies and opens the game
  README.txt          this file (installed as nfs4_sdl.README.txt)
  debug/              the hang watcher (hang_watch.py) and the thread dump through gdb
  install.py          the installer
  MANIFEST.sha1       the SHA-1 of each file of the package

1. System packages (Arch)
-------------------------
  sudo pacman -Syu
  sudo pacman -S --needed sdl3 gdb python

The game needs SDL 3.4 or newer. gdb and python are needed only for --watch and the installer.

2. The game folder
------------------
Copy the whole game folder from Windows to Linux, once, to a place your user can write to (for example ~/nfs4hs).
It must have nfs4.ini, the SaveData folder and the Data, Cars etc. folders. File names on Linux are case sensitive:
copy without renaming anything.

3. Install
----------
  tar xzf nfs4-linux-<version>.tar.gz
  python3 nfs4-linux-<version>/install.py ~/nfs4hs

The installer checks the package against MANIFEST.sha1, backs up SaveData to ~/nfs4hs-backups/ and copies the files
to the game folder. What it installed is listed in ~/nfs4hs/nfs4_sdl.install. To remove it:

  python3 nfs4-linux-<version>/install.py ~/nfs4hs --remove

(it deletes only the files that did not change since the install; the files of the game are not touched).

4. Play
-------
  ~/nfs4hs/nfs4_sdl.sh             checks and opens the game
  ~/nfs4hs/nfs4_sdl.sh --check     only checks the dependencies
  ~/nfs4hs/nfs4_sdl.sh --softgl    software OpenGL (Mesa's llvmpipe): for a graphics card or a virtual machine
                                   without OpenGL 3.3 core. Slower, and uses more CPU
  ~/nfs4hs/nfs4_sdl.sh --watch     opens with the hang watcher beside it: if the game hangs, it dumps the threads to
                                   ~/nfs4hs/nfs4_sdl.dumps/ and closes the game; Enter in the terminal does the same
                                   at once

The game opens full screen. The SDL options are in the [SDL] section of nfs4.ini (for example Window=1 to open in a
window, AutoDrive=2 for the autopilot, Rumble=0 without rumble). Alt+Enter switches between full screen and window.
Pause/Break turns the autopilot on and off in a race.

Logs (in the game folder)
-------------------------
  nfs4_sdl.log      SDL, the video (the line "GL:" gives the card and the OpenGL version), the sound and the controls
  nfs4_static.log   the faults (it exists only if the game crashes)
  nfs4_sdl.dumps/   the dumps of --watch

Virtual machine (VirtualBox)
----------------------------
Use the VMSVGA adapter with 3D acceleration on (with the virtual machine off): OpenGL is then SVGA3D, 4.1 core, and
the game runs on it. If the "GL:" line of the log says less than 3.3 core, or the image comes out wrong, open with
--softgl. For a controller, turn on VirtualBox's USB. If the Xbox controller does not pass through the Devices > USB
menu (the Windows Xbox driver holds it), create a USB filter for it in the virtual machine (045e:0b12 for the Series
X|S) and unplug and plug the cable again: VirtualBox takes it on connection. Remove the filter afterwards, or the
controller always goes to the virtual machine.

Local network (LAN)
-------------------
The game talks to the original Need for Speed: High Stakes and to other copies of this one over the TCP/IP of the
LAN, in both roles (tested against the original on Windows). Only the host receives connections, on TCP port 1030:
the others connect to it, and nothing connects back to those who join. If the other machine does not find the
session, open TCP port 1030 in the host's firewall (on Arch, nftables or ufw, if they are on). The ports in use are
in nfs4_sdl.log, on the "net:" lines.
