#!/bin/sh
# Bounds check on a Vec range index: hi > len traps.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_slice_oob \
    "$(dirname "$0")/fixtures/ok_std_vec_slice_oob.craft" \
    --trap --err-has "index 4 out of range for length 2"
