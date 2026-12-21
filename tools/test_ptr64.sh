#!/usr/bin/env bash
# Test of the macros of the places with a pointer (spec R09b T03, D28): tests/unit/src/ptr64.c with nfs4_types.h and
# src/include/ptr64.h, built by the compilers of unit_compilers (the target ptr64 of
# tests/unit/unit_tests.cmake; until spec R09c also by Clang i686, the tag i686-final). Output dir: build/unit/ptr64.
# Exit code 0 when every check passes.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/ptr64
mkdir -p $OUT
source tools/unit_build.sh
rc=0
# since spec R10a (T09) with the two compilers of the system (clang and gcc; on Linux linux and linux-gcc)
for t in $(unit_compilers); do
  unit_build $t ptr64
  $RUN $OUT/ptr64_$t$EXE > $OUT/$t.txt || rc=1
  head -1 $OUT/$t.txt | sed "s/^/$t: /"
  grep -h FAIL $OUT/$t.txt | sed "s/^/$t: /" || true
  tail -1 $OUT/$t.txt | sed "s/^/$t: /"
done
[ $rc -eq 0 ] && echo "test_ptr64: OK"
exit $rc
