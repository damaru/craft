#!/bin/sh
# Runtime regression test for stdlib v4 fixes (arena, slice, map, rc, cell,
# atomic, fs, time, log, str, path, math, hash, mem, fmt).
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_v4_fixes "$(dirname "$0")/fixtures/ok_std_v4_fixes.craft" \
    --exit 0 --out ""
