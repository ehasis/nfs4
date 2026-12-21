#!/usr/bin/env bash
# Test of the platform's exception guard (spec R08a T06): tests/unit/src/sdl_exc.c with src/platform/sdl_win32.c,
# built by Clang x86-64 and by GCC x86-64 (the flags of the platform and the link options of the game: the target sdl_exc of
# tests/unit/unit_tests.cmake, spec R08c T09). In Clang the guard is a __try/__except (spec R09b D24); in GCC the
# process's top-level filter with a stack of guards per thread (spec R09c D44). Their output must be the one of the
# Open Watcom build, frozen in tests/unit/ref/sdl_exc.txt (spec R08c T05, D39); the "SEH chain" of the checks reads as
# empty on x86-64. Run it without a debugger. Output dir: build/unit/sdl_exc. Exit code 0 when every check passes
# and the lines are those of the reference. Until spec R09c also Clang i686, with the frame of its own in FS:[0] (the
# tag i686-final).
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/sdl_exc
REF=tests/unit/ref/sdl_exc.txt
mkdir -p $OUT
source tools/unit_build.sh
# on Linux (spec R10a) the guard of src/platform/sdl_posix.c (signals), by the two compilers of the system
for t in $(unit_compilers); do unit_build $t sdl_exc; done
rc=0
for t in $(unit_compilers); do
  $RUN $OUT/sdl_exc_$t$EXE > $OUT/$t.txt 2> $OUT/$t.err.txt || rc=1
  sed "s/^/$t: /" $OUT/$t.err.txt
  tail -1 $OUT/$t.txt | sed "s/^/$t: /"
  grep -h FAIL $OUT/$t.txt | sed "s/^/$t: /" || true
  # --strip-trailing-cr: the reference is the stdout of a Windows program (CRLF); on Linux the lines end in LF
  if ! diff --strip-trailing-cr $REF $OUT/$t.txt; then
    echo "test_sdl_exc: the output of $t differs from the reference ($REF)"
    rc=1
  fi
done
[ $rc -eq 0 ] && echo "test_sdl_exc: OK"
exit $rc
