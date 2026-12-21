#!/usr/bin/env bash
# Test of the compiler layer (spec R08a T02): tests/unit/src/cc.c with the helpers of src/include/cc.h, built by Clang
# x86-64 (llvm-mingw, tools/toolenv.sh) and by GCC x86-64, each with the flags of the game and of the platform (the
# targets cc_game and cc_plat of tests/unit/unit_tests.cmake, spec R08c T09), and by the x87 build (Clang, -mno-sse,
# the game's flags). x86-64 since spec R09c (until then Clang and GCC i686: the tag i686-final). Each build checks its
# values against the expected ones, and its output must be, line for line, the frozen one: for the x87 build that of
# Open Watcom, tests/unit/ref/cc.txt (spec R08c T05, D39; the edge cases of fistp are the x87's of spec A07), and for
# the product, whose cc.h is C, tests/unit/ref/cc-sse.txt (spec A07 D10: it differs only in the copy of a signaling
# NaN). Output dir: build/unit/cc.
# Exit code 0 when all pass.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/cc
mkdir -p $OUT
source tools/unit_build.sh
# on Linux (spec R10a) the compilers of the system, linux and linux-gcc; no x87 there (D8)
vs=""
for c in $(unit_compilers); do
  unit_build $c cc_game cc_plat
  vs="$vs ${c}_game ${c}_plat"
done
if [ "$(uname -s)" != Linux ]; then
  unit_build x87 cc_game
  vs="$vs x87_game"
fi
rc=0
for v in $vs; do
  if [ $v = x87_game ]; then REF=tests/unit/ref/cc.txt; else REF=tests/unit/ref/cc-sse.txt; fi
  $RUN $OUT/cc_$v$EXE > $OUT/$v.txt || rc=1
  tail -1 $OUT/$v.txt | sed "s/^/$v: /"
  grep MISMATCH -A1 $OUT/$v.txt || true
  # --strip-trailing-cr: the reference is the stdout of a Windows program (CRLF); on Linux the lines end in LF
  if ! diff --strip-trailing-cr $REF $OUT/$v.txt; then
    echo "test_cc: the output of $v differs from the reference ($REF)"
    rc=1
  fi
done
[ $rc -eq 0 ] && echo "test_cc: OK"
exit $rc
