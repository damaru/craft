#!/bin/sh
# Trap coverage for std/vec: reserve_overflow.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_reserve_overflow \
    "$(dirname "$0")/fixtures/ok_std_vec_reserve_overflow.craft" --trap --err-has "Vec.reserve: capacity overflow"
