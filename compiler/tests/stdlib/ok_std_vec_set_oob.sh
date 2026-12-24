#!/bin/sh
# Trap coverage for std/vec: set_oob.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_set_oob \
    "$(dirname "$0")/fixtures/ok_std_vec_set_oob.craft" --trap --err-has "index out of bounds"
