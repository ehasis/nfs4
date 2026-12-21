#!/usr/bin/env bash
# Test of the paths outside Windows (spec R10a T05, D15/D16): tests/unit/src/sdl_path.c with the platform's files
# (src/platform/sdl_file.c), the ini files (sdl_ini.c) and the game's C library (src/runtime/nfs4_libc.c), by the
# two compilers of Linux. It runs on a tree of a file system that tells the case of the names apart (a folder of /tmp: build/ is on
# the NTFS of Windows under the WSL, which does not), made fresh for each compiler. On Windows the paths are the
# system's, and tools/test_sdl_file.sh compares the platform with Win32: nothing to run there.
# Exit code 0 when every check passes.
set -e
cd "$(dirname "$0")/.."
if [ "$(uname -s)" != Linux ]; then
  echo "test_sdl_path: Linux only (on Windows: tools/test_sdl_file.sh)"; exit 0
fi
OUT=build/unit/sdl_path
mkdir -p $OUT
source tools/unit_build.sh
rc=0
for c in $(unit_compilers); do
  unit_build $c sdl_path
  work=$(mktemp -d /tmp/nfs4-sdl_path.XXXXXX)
  exe=$(pwd)/$OUT/sdl_path_$c
  (cd $work && $RUN $exe) > $OUT/$c.txt || rc=1
  rm -rf $work
  tail -1 $OUT/$c.txt | sed "s/^/$c: /"
  grep FAIL $OUT/$c.txt | sed "s/^/$c: /" || true
done
[ $rc -eq 0 ] && echo "test_sdl_path: OK"
exit $rc
