#!/bin/sh
# Runtime test for generic std/hash helpers: log_of, hash_with,
# write_u64/write_str and direct Hash.hash with an operation type argument.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_hash_generic \
    "$(dirname "$0")/fixtures/ok_std_hash_generic.craft" --exit 0 --out ""
