#!/bin/sh
# Trap coverage for std/vec: insert_oob.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_insert_oob \
    "$(dirname "$0")/fixtures/ok_std_vec_insert_oob.craft" --trap --err-has "Vec.insert: requires(idx <= self.len())"
