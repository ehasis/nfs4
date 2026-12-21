#!/usr/bin/env bash
# Test of the game's C library (spec R08a T03): tests/unit/src/nfs4_libc.c with src/runtime/nfs4_libc.c, built by
# Clang x86-64 with the flags of nfs4_libc.c in the game (the target test_libc of tests/unit/unit_tests.cmake, spec R08c T09). strstr and strncmp are checked against their plain definition; for the others (rand, strtok,
# qsort, stricmp, strupr, itoa, sprintf) the oracle was Open Watcom's own functions, and since spec R08c (T05, D39)
# the digest of each group must be the one frozen from the Open Watcom build in tests/unit/ref/libc.txt.
# Output dir: build/unit/libc. Exit code 0 when all pass.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/libc
REF=tests/unit/ref/libc.txt
mkdir -p $OUT
source tools/unit_build.sh
# Windows: Clang; Linux (spec R10a): the two compilers of the system, linux and linux-gcc
ccs=$(unit_compilers)                   # clang and gcc; on Linux linux and linux-gcc (spec R10a T10)
rc=0
for c in $ccs; do
  unit_build $c test_libc
  $RUN $OUT/test_libc$EXE > $OUT/out.txt || rc=1
  grep -v '^digest' $OUT/out.txt | sed "s/^/$c: /"
  grep '^digest' $OUT/out.txt > $OUT/digest.txt || true
  if ! diff $REF $OUT/digest.txt; then
    echo "test_libc: the digests of $c differ from Open Watcom's ($REF)"
    rc=1
  fi
done
[ $rc -eq 0 ] && echo "test_libc: OK"
exit $rc
