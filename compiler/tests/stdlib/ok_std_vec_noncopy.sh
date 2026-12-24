#!/bin/sh
# Non-Copy VecIntoIter moves, drop remaining elements, and String vectors.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_noncopy \
    "$(dirname "$0")/fixtures/ok_std_vec_noncopy.craft" --exit 0 --out ""
