#!/bin/sh
# ISS-186: an item-level `const` array with a literal initialiser.
#
# `const A: [3]i32 = [1, 2, 3];` passed `craft check` and then stopped in
# lowering with "E600-slice: unsupported construct HX_ARRAY", while the same
# initialiser as a `var` lowered.  The CT stage had folded the literal and
# stored the value on the constant; item_ty.c's const_ty then types the
# initialiser only when `!cval || m3_typeable(init)`, and m3_typeable did not
# know HX_ARRAY/HX_TUPLE, so the literal's nodes were left untyped and the
# emitter refused to spell an array of unknown type.
#
# m3_typeable now claims an aggregate literal when every element is typeable
# (the same rule ISS-181 needed for HX_STRUCTLIT).  The literal renders as a
# file-scope brace list through the existing static_init mechanism (ISS-164,
# ISS-168), including nested literals and a `[0, ..]` zero-filled tail.
#
# The emitted declarations must read as brace lists, compile under gcc and
# clang with -Wpedantic -Werror, and the program must exit 46 = 1+2+3+0+7+30+3.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_array_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_array_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_array_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/ca.craft" <<'SC'
const A: [3]i32 = [1, 2, 3];
const Z: [4]i32 = [0, ..];
const M: [2][2]i32 = [[4, 5], [6, 7]];
const N: usize = 3;
const B: [N]i32 = [10, 20, 30];

fn main() -> i32 {
    return A[0] + A[1] + A[2] + Z[3] + M[1][1] + B[2] + (N as i32);
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/ca.craft" -o "$TMP/ca" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/ca.c
if [ -f "$C" ]; then
    if grep -qF 'g_A[3] = { ((int32_t)1), ((int32_t)2), ((int32_t)3) };' "$C"; then
        pass "an array-literal const is a brace initialiser"
    else
        bad "no brace-form 'g_A[3]' in the emitted C"
        grep -n 'g_A' "$C" >&2 || true
    fi
    if grep -qF 'g_M[2][2] = { { ((int32_t)4), ((int32_t)5) }, { ((int32_t)6), ((int32_t)7) } };' "$C"; then
        pass "a nested array-literal const flattens recursively"
    else
        bad "the nested array-literal const is not flattened"
        grep -n 'g_M' "$C" >&2 || true
    fi
    if grep -qF 'g_Z[4] = { ((int32_t)0) };' "$C"; then
        pass "a zero-filled array literal keeps the brace form"
    else
        bad "the zero-filled array literal is not a brace list"
        grep -n 'g_Z' "$C" >&2 || true
    fi
    if grep -qF 'g_B[3] = { ((int32_t)10), ((int32_t)20), ((int32_t)30) };' "$C"; then
        pass "an item const used as a length stays folded, not a VLA"
    else
        bad "the array length const did not lower as a fixed bound"
        grep -n 'g_B' "$C" >&2 || true
    fi
    if grep -qE '^static const int32_t g_[A-Z]+\[[0-9]+\] = \(\(' "$C"; then
        bad "a file-scope const array initialiser is still a compound literal"
        grep -nE '^static const int32_t g_[A-Z]+\[[0-9]+\] = \(\(' "$C" >&2 || true
    else
        pass "no file-scope const array initialiser is a compound literal"
    fi
else
    bad "no generated C at $C"
fi

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_const_array_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/ca.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/ca" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 46 ]; then
        pass "program exits 46 (reads the const arrays)"
    else
        bad "program exit $rc, wanted 46 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
