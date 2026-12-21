#!/usr/bin/env bash
# The build of the game: build/sdl/nfs4_static.exe + SDL3.dll + linked.map, entirely from source, by Clang x86-64
# (llvm-mingw) through CMake and Ninja (CMakeLists.txt, cmake/llvm-mingw-x86_64.cmake): the recompiled code (src/game
# and src/lib by area since spec A12, all C since spec R06), the data of nfs4.exe (src/data/nfs4_data.c: .idata, .data,
# .bss), the resources (src/res/nfs4.rc), the platform layer on SDL3 (src/platform/: window, events, input, sound,
# threads, files, network and the built-in video driver, specs R03 to R04), the game's C library
# (src/runtime/nfs4_libc.c, spec R08a) over the UCRT and the start-up (src/runtime/static_main.c).
# Since spec R08c this is a wrapper of CMake (D11): Open Watcom went with it (the tag ow-final). Since spec R09c (D39,
# D42) every build is x86-64: the i686 one went (the last commit with it: the tag i686-final), and with it the check of
# the data against nfs4.exe (gen_data.py), which held only in the i686 layout. nfs4.exe is read only by the check of
# the resources at the end, if it is there.
# Usage: bash tools/build.sh -> build/sdl, the product: x86-64 with SSE, the game code at -O2 (D41)
#        HEADLESS=1 bash tools/build.sh -> build/headless-sdl, the headless mode (src/headless/headless.c; sdl_plat.c
#        with a hidden window, no controllers, the original clock that the deterministic clock takes over; the null
#        sound driver of the headless mode; the null THRASH driver in drivers/null/, spec R08b D30), with SSE: its
#        references are tests/headless/ref-sse (spec R09c D38)
#        X87=1 HEADLESS=1 -> build/x87-headless-sdl: the x87 build of verification (spec R09b D18: -mno-sse, the game
#        code at -O0), the exact network against the references that came from i686 (tests/headless/ref, D38); headless
#        only (tools/x87_scan.py cannot see the calls through a function pointer of the built-in video driver)
#        FAST=1: only what changed is recompiled (Ninja); without it everything is (--clean-first)
#        GCC=1 (spec R08c D38; x86-64 since spec R09c D43): the same through GCC x86-64 (cmake/gcc-x86_64.cmake), the
#        cross-check of the Clang build, with SSE only -> build/gcc-sdl (HEADLESS=1: build/gcc-headless-sdl)
#        OPT=<flags> (spec R09c T04): the optimization of the game code (NFS4_GAME_OPT); by default -O2 with SSE and
#        -O0 in the x87 build (D33 of spec R08b)
#        CLANG=1 (spec R08b), X64=1 and SSE=1 (spec R09b): accepted, with no effect (the x86-64 with SSE is the default)
#        Linux (spec R10a D9): on Linux the same script builds with the toolchain of the system (cmake/linux-clang.cmake,
#        GCC=1 cmake/linux-gcc.cmake) -> build/linux-sdl, build/linux-headless-sdl, build/linux-gcc-sdl,
#        build/linux-gcc-headless-sdl (no X87=1 there: D8). In Git Bash, LINUX=1 runs it in the WSL (Ubuntu), with the
#        same variables.
#        ARM64=1 (spec R11a D1): Linux ARM64, by the Clang of the WSL with the libraries of ~/nfs4-arm64
#        (tools/linux/arm64_env.sh, cmake/linux-arm64-clang.cmake) -> build/linux-arm64-sdl, with HEADLESS=1
#        build/linux-arm64-headless-sdl; ~/nfs4-arm64/qemu runs them. Clang and SSE-like floats only (D2). In Git Bash,
#        ARM64=1 LINUX=1
set -e
cd "$(dirname "$0")/.."
if [ -n "$WIN32" ] || [ -n "$POISON" ]; then echo "WIN32=1 and POISON=1 went with spec R07: only the SDL build"; exit 1; fi
if [ -n "$LINUX" ] && [ "$(uname -s)" != Linux ]; then
  # each variable one argument, and --exec: no shell of the WSL splits OPT="-O1 -g" (spec R10a review 1)
  vars=()
  for v in HEADLESS FAST GCC OPT X87 ARM64; do [ -n "${!v}" ] && vars+=("$v=${!v}"); done
  exec wsl -d Ubuntu --cd "$(pwd -W)" --exec env "${vars[@]}" bash tools/build.sh "$@"
fi
source tools/toolenv.sh
# the generated headers (gen_re.py test-compiles them in Clang since spec R08c T06)
$NFS4_PY -I tools/gen_re.py protos
if [ ! -f src/include/data/nfs4_globals.h ] || [ symbols/globals.agents.tsv -nt src/include/data/nfs4_globals.h ] \
   || [ symbols/globals.dynimports.tsv -nt src/include/data/nfs4_globals.h ]; then
  $NFS4_PY -I tools/gen_re.py globals
fi
if [ -n "$X87" ] && [ -n "$GCC" ]; then echo "X87=1 is the Clang build only (spec R09c D43)"; exit 1; fi
if [ -n "$X87" ] && [ -z "$HEADLESS" ]; then echo "X87=1 is the headless mode only (HEADLESS=1)"; exit 1; fi
if [ -n "$ARM64" ]; then
  if [ "$(uname -s)" != Linux ]; then echo "ARM64=1 is Linux only: ARM64=1 LINUX=1 (spec R11a D1)"; exit 1; fi
  if [ -n "$GCC$X87" ]; then echo "ARM64=1 is the Clang build only, without X87=1 (spec R11a D2)"; exit 1; fi
  CC_NAME=clang; TOOLCHAIN=cmake/linux-arm64-clang.cmake; PREFIX=linux-arm64-
elif [ "$(uname -s)" = Linux ]; then
  if [ -n "$X87" ]; then echo "X87=1 is Windows only (spec R10a D8)"; exit 1; fi
  if [ -n "$GCC" ]; then CC_NAME=gcc; TOOLCHAIN=cmake/linux-gcc.cmake; PREFIX=linux-gcc-
  else CC_NAME=clang; TOOLCHAIN=cmake/linux-clang.cmake; PREFIX=linux-; fi
elif [ -n "$GCC" ]; then CC_NAME=gcc; TOOLCHAIN=cmake/gcc-x86_64.cmake; PREFIX=gcc-
else CC_NAME=clang; TOOLCHAIN=cmake/llvm-mingw-x86_64.cmake; PREFIX=""; fi
if [ -n "$X87" ]; then PREFIX=x87-; X87OPT="-DNFS4_X87=ON"; else X87OPT="-DNFS4_X87=OFF"; fi
# the optimization of the game code (D41 of spec R09c): -O2 with SSE, -O0 with the x87
if [ -z "$OPT" ]; then
  if [ -n "$X87" ]; then OPT=-O0; else OPT=-O2; fi
fi
if [ -n "$HEADLESS" ]; then OUT=build/${PREFIX}headless-sdl; HLOPT=ON; else OUT=build/${PREFIX}sdl; HLOPT=OFF; fi
# a folder made by another toolchain (an i686 build, before spec R09c): CMake refuses to change it
if [ -f $OUT/CMakeCache.txt ] && ! grep -q "^CMAKE_TOOLCHAIN_FILE:.*${TOOLCHAIN#cmake/}$" $OUT/CMakeCache.txt; then
  rm -rf $OUT
fi
# NFS4_GAME_OPT explicit: a value left in the cache of this folder by a measurement would stay (spec R08c review 1)
cmake -S . -B $OUT -G Ninja -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN -DNFS4_HEADLESS=$HLOPT "-DNFS4_GAME_OPT=$OPT" $X87OPT \
  > /dev/null
CLEAN="--clean-first"
[ -n "$FAST" ] && CLEAN=""
cmake --build $OUT $CLEAN 2>&1 | tee $OUT/build.txt
[ ${PIPESTATUS[0]} -ne 0 ] && exit 1
# no warning in the Clang build (D23 of spec R08b); in the GCC one, but for the call through another function type,
# which GCC cannot turn off (CMakeLists.txt; spec R08c T02)
if grep 'warning:' $OUT/build.txt | grep -qv 'warning: function called through a non-compatible type'; then
  echo "build: warnings in the $CC_NAME build, see above"; exit 1
fi
# the checks of the end: no assembly (spec R06 T11); the resources against nfs4.exe (they do not depend on the layout)
$NFS4_PY -I tools/static_noasm_check.py $OUT/linked.map
# no long in a declaration (spec R10a D10: 4 bytes on Win64, 8 on Linux)
$NFS4_PY -I tools/lp64_check.py
# the game calls its own C library functions, not the system's (spec A06 D10)
$NFS4_PY -I tools/libc_check.py
EXE="$($NFS4_PY -I tools/localcfg.py game_dir 2>/dev/null)/nfs4.exe"     # game_dir of local.cfg; skipped without it
if [ "$(uname -s)" != Linux ] && [ -f "$EXE" ]; then $NFS4_PY -I tools/gen_rsrc.py check $OUT/nfs4_static.exe; fi
# the x87 build (spec R09b D18): no call with a float by value that leaves it but through the SSE shim
if [ -n "$X87" ]; then $NFS4_PY -I tools/x87_scan.py $OUT
# the others (spec A07 D11): no x87 instruction at all, but in the start-up of the system (ARM64 has none)
elif [ -z "$ARM64" ]; then
  if [ "$(uname -s)" = Linux ]; then BIN=$OUT/nfs4_static; else BIN=$OUT/nfs4_static.exe; fi
  $NFS4_PY -I tools/nox87_check.py $BIN $OUT/linked.map
fi
