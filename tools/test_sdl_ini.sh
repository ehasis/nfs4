#!/usr/bin/env bash
# Differential test of the SDL build's INI files (spec R03 T06): src/platform/sdl_ini.c against Windows'
# GetPrivateProfile*/WritePrivateProfileStringA on the same files: edge cases (tests/unit/src/sdl_ini.c) and every
# key of the game's own ini files (copied, read only, from the game folder: nfs4.ini, the THRASH drivers' thrash.ini, the
# tracks' Tr*.ini). Output dir: build/unit/sdl_ini. Built by Clang x86-64 (the target sdl_ini of
# tests/unit/unit_tests.cmake, spec R08c T09; until then by Open Watcom). Exit code 0 when there is no mismatch.
set -e
cd "$(dirname "$0")/.."
GAME="$(python -I tools/localcfg.py game_dir 2>/dev/null || true)"     # game_dir of local.cfg; without it, only the edge cases
OUT=build/unit/sdl_ini
rm -rf $OUT/work
mkdir -p $OUT/work/game
source tools/unit_build.sh
# the game's ini files, copied under names of their own
FILES=""
n=0
if [ -d "$GAME" ]; then
  for f in "$GAME/nfs4.ini" "$GAME"/drivers/*/thrash.ini "$GAME"/Data/Tracks/*/Tr*.ini; do
    [ -f "$f" ] || continue
    n=$((n + 1))
    cp "$f" "$OUT/work/game/g$n.ini"
    FILES="$FILES game/g$n.ini"
  done
fi
echo "game ini files: $n"
# Clang and GCC (spec R10a T10), each built and run in turn (the exe has one name)
rc=0
for c in clang gcc; do
  unit_build $c sdl_ini
  echo "== $c"
  (cd $OUT/work && ../sdl_ini_test.exe $FILES) || rc=1
done
exit $rc
