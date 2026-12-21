# Building nfs4

Every build is 64-bit and comes entirely from the sources in this repository. To run the result you need an installed
copy of **Need for Speed: High Stakes**, version 4.50 with the community Modern Patch: the executable reads the game's
own data (`Data/`, `Cars/`, `SaveData/`, `nfs4.ini`...) from the folder it runs in.

## Windows (the main build)

### What you need

- **Git for Windows** (its Git Bash runs the `.sh` scripts).
- **Python 3** (3.10 or newer) on the `PATH` as `python`.
- The toolchain, unpacked under `ext/` at the root of the checkout (`ext/` is not in git). `tools/toolenv.sh` expects
  this layout:
  - `ext/llvm-mingw/`: [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) 20261202, UCRT, x86_64 host (Clang and
    lld; the main compiler);
  - `ext/gcc-x86_64/`: GCC x86-64 from [WinLibs](https://winlibs.com) (16.2.0, posix-seh, UCRT; only for the GCC
    cross-check build);
  - `ext/cmake/`: [CMake](https://cmake.org) 4.5.1 (Windows x86_64 zip, so that `ext/cmake/bin/cmake.exe` exists);
  - `ext/ninja/`: [Ninja](https://ninja-build.org) 1.13.2 (`ext/ninja/ninja.exe`);
  - `ext/sdl3-mingw/SDL3-3.4.20/`: [SDL3](https://github.com/libsdl-org/SDL/releases) 3.4.20,
    `SDL3-devel-3.4.20-mingw` (the build uses its `x86_64-w64-mingw32` part and copies `SDL3.dll` next to the exe).

  Newer versions usually work, but the reference traces of the tests were made with these, and a different compiler can
  change the floating-point results (see [docs/testing.md](docs/testing.md)).
- Optional: `local.cfg` (copy `local.cfg.example`) with `game_dir` set to your game folder. The build itself does not
  need it; the resource check at the end of the build, the tests and the install script do.

### Build

From Git Bash, at the root of the checkout:

```bash
bash tools/build.sh                    # the product: build/sdl/nfs4_static.exe + SDL3.dll (Clang, SSE, game code -O2)
FAST=1 bash tools/build.sh             # the same, recompiling only what changed
HEADLESS=1 bash tools/build.sh         # the headless mode used by the tests: build/headless-sdl
X87=1 HEADLESS=1 bash tools/build.sh   # the x87 verification build (-mno-sse, -O0): build/x87-headless-sdl
GCC=1 bash tools/build.sh              # the GCC cross-check: build/gcc-sdl (with HEADLESS=1: build/gcc-headless-sdl)
```

The build is a wrapper over CMake and Ninja. It regenerates the headers in `src/include/data/` from `symbols/`, fails
on any compiler warning, and ends with the project's checks (no assembly, no `long` in declarations, the game's own
libc functions, no x87 instruction in the product).

### Play

`tools/install_sdl.py` copies the build into the game folder of `local.cfg` as `nfs4_sdl.exe` + `SDL3.dll`, next to
the original executable, after backing up `SaveData` to `backups/savedata/<date-time>/`:

```bash
python -I tools/install_sdl.py              # backup + install
python -I tools/install_sdl.py --dry-run    # only show what would be installed
python -I tools/install_sdl.py --remove     # remove what it installed
```

Then run `nfs4_sdl.exe` from the game folder. Its options are in the `[SDL]` section of `nfs4.ini` (for example
`Window=1` for a window, `AutoDrive=2` for the autopilot); `Alt+Enter` switches between full screen and window. If the
game hangs, `python -I tools/debug/hang_watch.py` started beside it dumps the threads.

## Linux (x86-64)

Linux builds run on any recent distribution with Clang (or GCC), lld, CMake, Ninja, pkg-config and SDL 3.4 or newer.
The project's own Linux machine is Ubuntu 26.04 under WSL2:

```bash
sudo apt-get install -y clang lld gcc g++ cmake ninja-build pkg-config libsdl3-dev gdb python3
```

On Linux the same script builds with the system toolchain:

```bash
bash tools/build.sh                    # build/linux-sdl/nfs4_static
HEADLESS=1 bash tools/build.sh         # build/linux-headless-sdl
GCC=1 bash tools/build.sh              # build/linux-gcc-sdl
```

From Git Bash on Windows, `LINUX=1 bash tools/build.sh` runs the same build inside the WSL (`wsl -d Ubuntu`), on the
same checkout.

To play, copy the whole game folder from Windows to Linux once (file names are case sensitive: do not rename anything)
and install the package made by `tools/linux_pack.py`; `tools/linux/README.txt` (shipped inside the package) explains
the installer and the start script `nfs4_sdl.sh`. `tools/linux_game.py` keeps a copy of the game folder in `~/nfs4hs`
for the Linux test runs.

## Linux ARM64

The ARM64 build is cross-compiled in the WSL with Clang and run by QEMU (user mode):

```bash
bash tools/linux/arm64_env.sh          # once, inside the WSL: ARM64 libraries and qemu-aarch64 in ~/nfs4-arm64
                                       #   (no sudo needed)
ARM64=1 LINUX=1 bash tools/build.sh    # from Git Bash; build/linux-arm64-sdl (with HEADLESS=1, -headless-sdl)
```

## Output folders

Each build writes to its own folder under `build/` (`sdl`, `headless-sdl`, `x87-headless-sdl`, `gcc-sdl`,
`linux-sdl`, `linux-arm64-sdl`...), with the executable, `linked.map` and `build.txt` (the compiler output). `build/`
can be deleted at any time.

## Verifying a change

See [docs/testing.md](docs/testing.md) for the headless network and the unit tests, and
[CONTRIBUTING.md](CONTRIBUTING.md) for what each kind of change must pass.
