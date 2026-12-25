#!/usr/bin/env bash
# Test of the texture packs of the video driver (spec A15): tests/unit/src/sdl_texpack.c with src/platform/sdl_texpack.c, by
# the two compilers of the system: the identity of a texture, pack.ini and the images, valid and broken. Output
# dir: build/unit/sdl_texpack. Exit code 0 when every check passes.
set -e
cd "$(dirname "$0")/.."
OUT=build/unit/sdl_texpack
mkdir -p $OUT
source tools/unit_build.sh
rc=0
for t in $(unit_compilers); do
  unit_build $t sdl_texpack
  rm -rf $OUT/work-$t
  mkdir -p $OUT/work-$t
  $RUN $OUT/sdl_texpack_$t$EXE $OUT/work-$t | sed "s/^/$t: /"
  [ "${PIPESTATUS[0]}" -eq 0 ] || rc=1
done
[ $rc -eq 0 ] && echo "test_sdl_texpack: OK"
exit $rc
