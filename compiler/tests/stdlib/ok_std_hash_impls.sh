#!/bin/sh
# Runtime test for the Hash implementations of std/hash: byte encodings of
# primitives, c_* widening, Option, Result, tuples, slices, arrays, prefix-free
# str hashing and ByteLog equality.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_hash_impls \
    "$(dirname "$0")/fixtures/ok_std_hash_impls.craft" --exit 0 --out ""
