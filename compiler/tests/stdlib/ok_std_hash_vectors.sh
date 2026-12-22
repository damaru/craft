#!/bin/sh
# End-to-end runtime test for std/hash: FNV-1a, SipHash-2-4/1-3, SHA-256,
# ct_eq, reset, mix64/combine, hash_bytes/hash_str with known vectors and
# edge cases.  Uses out-dir mode (the mode the stdlib lowering supports fully
# for imported method calls).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_hash_vectors "$(dirname "$0")/fixtures/ok_std_hash_vectors.craft" \
    --exit 0 --out ""
