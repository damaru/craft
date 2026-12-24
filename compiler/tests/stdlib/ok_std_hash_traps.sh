#!/bin/sh
# Trap tests for std/hash: ByteLog fixed capacity and Sha256.update's 2^61-1
# byte limit.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
STD_USE_OUT_DIR=1 std_case ok_std_hash_bytelog_capacity \
    "$F/err_std_hash_bytelog_capacity.craft" --trap \
    --err-has "ByteLog.write: capacity (1024 bytes) exceeded"
kv=$?
STD_USE_OUT_DIR=1 std_case ok_std_hash_sha256_overflow \
    "$F/err_std_hash_sha256_overflow.craft" --trap \
    --err-has "Sha256.update: input exceeds 2^61 - 1 bytes"
sv=$?
[ "$kv" -eq 0 ] && [ "$sv" -eq 0 ]
