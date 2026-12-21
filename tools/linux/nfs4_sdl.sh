#!/bin/sh
# nfs4_sdl.sh: opens Need for Speed: High Stakes recompiled for Linux (spec R10b, D12), from the game folder where it
# was installed (tools/linux/install.py). Before opening it, checks the dependencies of the executable.
#
#   ./nfs4_sdl.sh            checks and opens the game
#   ./nfs4_sdl.sh --check    only checks (exit code 0: all good)
#   ./nfs4_sdl.sh --softgl   software OpenGL (Mesa's llvmpipe), for a graphics card without OpenGL 3.3 core
#   ./nfs4_sdl.sh --watch    opens with the hang watcher beside it (debug/hang_watch.py): Enter in this terminal
#                            dumps the threads and closes the game; the dumps go to nfs4_sdl.dumps/
# The options combine. Logs: nfs4_sdl.log (SDL, video, sound), nfs4_static.log (the faults), in this folder.
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
cd "$here" || exit 1
exe=./nfs4_sdl
check=0 softgl=0 watch=0
for a in "$@"; do
    case $a in
        --check) check=1 ;;
        --softgl) softgl=1 ;;
        --watch) watch=1 ;;
        -h|--help) sed -n '2,11p' "$0"; exit 0 ;;
        *) echo "nfs4_sdl.sh: unknown option: $a" >&2; exit 2 ;;
    esac
done

fail=0
if [ ! -x "$exe" ]; then
    echo "$exe is missing (or not executable) in $here" >&2
    exit 1
fi
missing=$(ldd "$exe" 2>&1 | grep 'not found')
if [ -n "$missing" ]; then
    echo "missing libraries:" >&2
    echo "$missing" >&2
    echo "install with: sudo pacman -S --needed sdl3 (and update the system: sudo pacman -Syu)" >&2
    fail=1
fi
sdl=$(ldd "$exe" 2>/dev/null | sed -n 's/.*libSDL3\.so[^ ]* => \([^ ]*\).*/\1/p' | head -n 1)
if [ -n "$sdl" ]; then
    real=$(readlink -f "$sdl")
    ver=$(basename "$real" | sed -n 's/^libSDL3\.so\.0\.\([0-9]*\)\.\([0-9]*\)$/\1.\2/p')
    minor=${ver%%.*}
    if [ -z "$ver" ]; then
        echo "warning: could not read the SDL3 version of $real" >&2
    elif [ "$minor" -lt 4 ]; then
        # the executable was built against SDL 3.4 (Ubuntu 26.04's): a 3.2 may lack functions it calls
        echo "SDL3 is 3.$ver, and the game needs 3.4 or newer: sudo pacman -Syu sdl3" >&2
        fail=1
    else
        echo "SDL3 3.$ver ($real)"
    fi
fi
if [ "$watch" = 1 ] && ! command -v gdb >/dev/null 2>&1; then
    echo "--watch needs gdb: sudo pacman -S --needed gdb" >&2
    fail=1
fi
if [ "$watch" = 1 ] && ! command -v python3 >/dev/null 2>&1; then
    echo "--watch needs python: sudo pacman -S --needed python" >&2
    fail=1
fi
if [ ! -d SaveData ] || [ ! -f nfs4.ini ]; then
    echo "this folder does not look like the game folder (no SaveData/ or nfs4.ini): $here" >&2
    fail=1
fi
if [ "$fail" != 0 ]; then
    exit 1
fi
if [ "$check" = 1 ]; then
    echo "all good"
    exit 0
fi

if [ "$softgl" = 1 ]; then
    LIBGL_ALWAYS_SOFTWARE=1
    export LIBGL_ALWAYS_SOFTWARE
fi
if [ "$watch" = 1 ]; then
    "$exe" &
    pid=$!
    python3 -I debug/hang_watch.py --name nfs4_sdl --map nfs4_sdl.map --out nfs4_sdl.dumps --wait 30
    wait "$pid"
    exit $?
fi
exec "$exe"
