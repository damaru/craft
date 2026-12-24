#!/bin/sh
# Vec of GC-carrying elements: traced buffer survives collection.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_gc \
    "$(dirname "$0")/fixtures/ok_std_vec_gc.craft" --exit 0 --out ""
