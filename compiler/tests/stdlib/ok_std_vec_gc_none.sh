#!/bin/sh
# Vec must also build and run with no GC binding (ordinary runtime allocator).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_gc_none \
    "$(dirname "$0")/fixtures/ok_std_vec_api.craft" --exit 0 --out "" \
    -- --gc-binding=none
