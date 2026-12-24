#!/bin/sh
# std-prototype p22: std/assert.craft trap macros (spec/lib/assert.md), the
# deferred equality forms are listed in the unit header.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_assert "$F/ok_std_assert.craft" --exit 0 --out "" --err "" || fail=1
std_case ok_std_assert_trap "$F/ok_std_assert_trap.craft" \
    --trap --err-has "ok_std_assert_trap.craft:" || fail=1
std_case ok_std_assert_msg_trap "$F/ok_std_assert_msg_trap.craft" \
    --trap --err-has "bucket count must be positive" || fail=1
std_case ok_std_assert_release "$F/ok_std_assert_release.craft" \
    --exit 0 --out "" --err "" -- --release || fail=1
std_case ok_std_assert_eq "$F/ok_std_assert_eq.craft" --exit 0 --out "" --err "" || fail=1
std_case ok_std_assert_eq_trap "$F/ok_std_assert_eq_trap.craft" \
    --trap --err-has "assertion failed: 1 == 2" --err-has "left: 1" --err-has "right: 2" || fail=1
exit "$fail"
