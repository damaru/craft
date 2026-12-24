#!/bin/sh
# Trap coverage for std/vec: capacity_overflow.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_capacity_overflow \
    "$(dirname "$0")/fixtures/ok_std_vec_capacity_overflow.craft" --trap --err-has "Vec.with_capacity: capacity overflow"
