#!/bin/sh
# Runtime and conformance coverage for std/rand (spec/lib/rand.md): generator
# vectors, entropy seeding, derived operations, object safety, and traps.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_rand "$F/ok_std_rand.craft" --exit 0 --out "" || fail=1
std_case ok_std_rand_trap_below "$F/ok_std_rand_trap_below.craft" \
    --trap --err-has "rand.below_u64: n must be > 0" || fail=1
std_case ok_std_rand_trap_range "$F/ok_std_rand_trap_range.craft" \
    --trap --err-has "rand.range_i64: lo must be < hi" || fail=1
std_case ok_std_rand_trap_range_ord "$F/ok_std_rand_trap_range_ord.craft" \
    --trap --err-has "rand.range_i64: lo must be < hi" || fail=1
exit "$fail"
