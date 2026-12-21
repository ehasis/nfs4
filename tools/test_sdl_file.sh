#!/usr/bin/env bash
# Differential test of the SDL build's files (spec R03 T07, T08): src/platform/sdl_file.c against the Win32 calls it
# replaces, each side on its own copy of the same files (tests/unit/src/sdl_file.c): open dispositions and access, reads
# and writes past the end, positions, cutting and extending, mappings, the null device, folders. Output dir:
# build/unit/sdl_file. Built by Clang x86-64 (the target sdl_file of tests/unit/unit_tests.cmake, spec R08c T09;
# until then by Open Watcom). Exit code 0 when there is no mismatch.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/sdl_file
rm -rf $OUT/work
mkdir -p $OUT/work
source tools/unit_build.sh
# Clang and GCC (spec R10a T10), each built and run in turn (the exe has one name)
rc=0
for c in clang gcc; do
  unit_build $c sdl_file              # with SDL3.dll next to the exe
  echo "== $c"
  (cd $OUT/work && ../sdl_file_test.exe) || rc=1
done
exit $rc
