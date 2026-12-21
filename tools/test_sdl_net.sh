#!/usr/bin/env bash
# Differential test of the SDL build's sockets (spec R03b T02): src/platform/sdl_net.c (plat_net.h) against wsock32
# called directly, the same script of loopback socket operations on each side (tests/unit/src/sdl_net.c): start-up,
# conversions, host name and address, TCP listen/accept/connect nonblocking, select with winsock's fd_set, send and
# recv with the game's length prefix, shutdown and close, errors, UDP. Output dir: build/unit/sdl_net. Built by Clang
# x86-64 (the target sdl_net of tests/unit/unit_tests.cmake, spec R08c T09; until then by Open Watcom). Exit code 0
# when the traces are equal. SDLNET_VERBOSE=1 prints the trace.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/sdl_net
source tools/unit_build.sh
# the frozen winsock trace (spec R10a T04): on Windows both sides are checked against it too (WRITE=1 writes it again
# from winsock); on Linux the sdln_* functions over the system's sockets, by the two compilers, must give it
REF=tests/unit/ref/sdl_net.txt
if [ "$(uname -s)" = Linux ]; then
  rc=0
  for c in $(unit_compilers); do
    unit_build $c sdl_net
    printf "%s: " $c; $RUN $OUT/sdl_net_test $REF || rc=1
  done
  exit $rc
fi
unit_build clang sdl_net
if [ -n "$WRITE" ]; then $OUT/sdl_net_test.exe --write $REF; fi
rc=0
printf "clang: "; $OUT/sdl_net_test.exe $REF || rc=1
unit_build gcc sdl_net                 # the GCC too (spec R10a T10)
printf "gcc: "; $OUT/sdl_net_test.exe $REF || rc=1
exit $rc
