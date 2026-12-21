#!/usr/bin/env bash
# Regenerate nfs4_types.h + nfs4_types_check.c from the type TSVs (tools/merge_types.py header) and compile both with
# the flags of the game (the target types of tests/unit/unit_tests.cmake): the layout of D28 of spec R09b (the i686
# body with markers, the blocks of pointers at their distances). Fails if the header doesn't compile or if any struct
# size / field offset differs from the TSVs (static asserts). The plain i686 layout went with spec A07.
# Since spec R10a (T09) with the two compilers of the system (unit_compilers: clang and gcc on Windows, linux and
# linux-gcc on Linux).
set -e
cd "$(dirname "$0")/.."
source tools/unit_build.sh
$NFS4_PY -I tools/merge_types.py header
n64=$(grep -c '^CHK(' symbols/types/nfs4_types_check.c)
for c in $(unit_compilers); do
  unit_build $c types
  echo "$c: nfs4_types.h compiles; all $n64 layout asserts pass"
done
echo "test_types: OK"
