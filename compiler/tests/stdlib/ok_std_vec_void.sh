#!/bin/sh
# Vec(void): capacity/len growth with no allocator calls.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_void \
    "$(dirname "$0")/fixtures/ok_std_vec_void.craft" --exit 0 --out ""
