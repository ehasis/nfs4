#!/usr/bin/env bash
# The ARM64 environment of the WSL (spec R11a T01, D3): ~/nfs4-arm64, made from the packages of Ubuntu without sudo
# and without touching the apt of the system (an apt configuration, lists and cache of its own, in the folder):
#   ~/nfs4-arm64/sysroot     the ARM64 libraries: glibc, libgcc, SDL3 and what they depend on (ports.ubuntu.com)
#   ~/nfs4-arm64/host        qemu-aarch64 of the x86-64 (qemu-user) and the libraries it needs
#   ~/nfs4-arm64/qemu        runs an ARM64 program: ~/nfs4-arm64/qemu <program> <arguments>
# The compiler is the Clang of the system, with --target and --sysroot (cmake/linux-arm64-clang.cmake).
# Usage, in the WSL: bash tools/linux/arm64_env.sh         (again: keeps the folder if complete)
#                    FORCE=1 bash tools/linux/arm64_env.sh (from scratch)
# NFS4_ARM64 changes the folder. To undo it, delete the folder.
set -e
[ "$(uname -s)" = Linux ] || { echo "arm64_env: run it in the WSL"; exit 1; }
TOP=${NFS4_ARM64:-$HOME/nfs4-arm64}
if [ -z "$FORCE" ] && [ -f "$TOP/ok" ]; then echo "arm64_env: $TOP is ready (FORCE=1 makes it again)"; exit 0; fi
. /etc/os-release
# only a folder of this script is made again
if [ -e "$TOP" ] && [ ! -f "$TOP/.nfs4-arm64" ]; then echo "arm64_env: $TOP is not a folder of this script"; exit 1; fi
rm -rf "$TOP"
mkdir -p "$TOP"
touch "$TOP/.nfs4-arm64"

# fetch <arch> <mirror> <folder> <package>...: the packages and all their dependencies, extracted into the folder
fetch() {
  local arch=$1 url=$2 dest=$3 apt=$TOP/apt-$1
  shift 3
  mkdir -p "$apt/state/lists/partial" "$apt/cache/archives/partial" "$apt/etc/preferences.d" "$apt/etc/apt.conf.d" "$dest"
  : > "$apt/status"
  cat > "$apt/etc/sources.list" <<EOF
deb [arch=$arch signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $url $VERSION_CODENAME main universe
deb [arch=$arch signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $url $VERSION_CODENAME-updates main universe
deb [arch=$arch signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $url $VERSION_CODENAME-security main universe
EOF
  cat > "$apt/apt.conf" <<EOF
APT::Architecture "$arch";
APT::Architectures { "$arch"; };
APT::Install-Recommends "false";
Dir::State "$apt/state";
Dir::State::status "$apt/status";
Dir::Cache "$apt/cache";
Dir::Etc "$apt/etc";
Dir::Etc::sourcelist "$apt/etc/sources.list";
Dir::Etc::sourceparts "-";
Debug::NoLocking "true";
EOF
  export APT_CONFIG=$apt/apt.conf
  apt-get -q update
  # with an empty status file the install takes the whole closure; --download-only installs nothing
  apt-get -q -y --download-only -o APT::Sandbox::User="$(id -un)" install "$@"
  unset APT_CONFIG
  # the links /lib -> usr/lib... come first: a package with a file in /lib then goes to usr/lib
  local d
  for d in bin lib sbin lib64; do mkdir -p "$dest/usr/$d"; ln -sfn "usr/$d" "$dest/$d"; done
  for d in "$apt"/cache/archives/*.deb; do
    case $(basename "$d") in base-files_*) continue ;; esac     # its own /lib links
    dpkg-deb --fsys-tarfile "$d" | tar -x -C "$dest" --keep-directory-symlink --no-same-owner
  done
  rm -rf "$apt/cache/archives"
}
fetch arm64 http://ports.ubuntu.com/ubuntu-ports "$TOP/sysroot" libc6-dev libgcc-15-dev libsdl3-dev
fetch amd64 http://archive.ubuntu.com/ubuntu "$TOP/host" qemu-user

# the absolute links of the packages, made relative to the sysroot
find "$TOP/sysroot" -type l -lname '/*' | while read -r l; do
  ln -sfn "$(realpath -m --relative-to="$(dirname "$l")" "$TOP/sysroot$(readlink "$l")")" "$l"
done
cat > "$TOP/qemu" <<EOF
#!/bin/sh
# runs an ARM64 program with the libraries of the sysroot (tools/linux/arm64_env.sh)
exec "$TOP/host/usr/bin/qemu-aarch64" -L "$TOP/sysroot" "\$@"
EOF
chmod +x "$TOP/qemu"

# the proof: libm, threads and SDL3 (no screen, no sound device) in an ARM64 program
cat > "$TOP/probe.c" <<'EOF'
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <sys/utsname.h>
static int run(void *p) { *(volatile int *)p = 42; return 7; }
int main(int argc, char **argv)
{
    volatile int v = 0;
    struct utsname u;
    int rc = 0, n;
    SDL_Window *w;

    (void)argv;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) || (w = SDL_CreateWindow("t", 64, 64, SDL_WINDOW_HIDDEN)) == NULL) {
        printf("SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_WaitThread(SDL_CreateThread(run, "t", (void *)&v), &rc);
    uname(&u);
    n = SDL_GetVersion();
    printf("%s, SDL %d.%d.%d (%s), exp2(0.5) = %.17g, thread %d %d\n", u.machine, SDL_VERSIONNUM_MAJOR(n),
           SDL_VERSIONNUM_MINOR(n), SDL_VERSIONNUM_MICRO(n), SDL_GetCurrentVideoDriver(), exp2(0.5 * argc), v, rc);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return !(v == 42 && rc == 7);
}
EOF
clang --target=aarch64-linux-gnu --sysroot="$TOP/sysroot" -fuse-ld=lld -O2 -Wall "$TOP/probe.c" -o "$TOP/probe" \
  -lSDL3 -lm -Wl,-rpath-link,"$TOP/sysroot/usr/lib/aarch64-linux-gnu"
SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy "$TOP/qemu" "$TOP/probe"
touch "$TOP/ok"
echo "arm64_env: $TOP ready ($("$TOP/host/usr/bin/qemu-aarch64" --version | head -1), $(du -sh "$TOP" | cut -f1))"
