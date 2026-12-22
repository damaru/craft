#!/bin/sh
# ISS-205(2): a folded prelude integer bound is a constant expression, not a call.
#
# `const A: u32 = u32.max_value();` was refused with
#
#   E600-slice: a call in a file-scope initialiser is not a constant expression
#   (C99 6.6p7)
#
# even though the CT stage had already folded it to 4294967295 (the Q179 /
# language.md §3.2 `T.min_value()`/`T.max_value()` fold, ct/interp_expr.c's
# HX_CALL case).  emit_const_scalar's expr_has_call guard saw the written call
# and sent the declaration down the expression path, where ex_call raises the
# refusal.  The guard was kept deliberately so an ordinary call stays refused;
# the fix distinguishes a folded intrinsic (its member-call shape, value known
# at CT, no call left to lower) from that ordinary call.
#
# The fixture declares u32/i32/u64/i64/u8 bounds (both ends of a type, plus a
# folded bound used inside a larger constant expression), checks the emitted
# C is the folded value with no intrinsic call left, compiles it on gcc and
# clang with -Wpedantic -Werror, and runs it: exit 127 = 1+2+4+8+16+32+64, one
# bit per constant whose run-time value equals a separately declared literal.
# A user function call in a const initialiser must still fail, by name, with
# the same C99 6.6p7 message.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_int_bound)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_int_bound: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_int_bound: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/mm.craft" <<'SC'
const A: u32 = u32.max_value();
const B: i32 = i32.min_value();
const C: u64 = u64.max_value();
const D: u8 = u8.max_value();
const E: u8 = u8.min_value();
const F: i64 = i64.max_value();
const G: u32 = u32.max_value() / 2;

const WA: u32 = 4294967295;
const WB: i32 = -2147483648;
const WC: u64 = 18446744073709551615;
const WD: u8 = 255;
const WG: u32 = 2147483647;
const WF: i64 = 9223372036854775807;

fn main() -> i32 {
    var r: i32 = 0;

    if A == WA { r = r + 1; }
    if B == WB { r = r + 2; }
    if C == WC { r = r + 4; }
    if D == WD { r = r + 8; }
    if E == 0 { r = r + 16; }
    if F == WF { r = r + 32; }
    if G == WG { r = r + 64; }
    return r;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/mm.craft" -o "$TMP/mm" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/mm.c
if [ -f "$C" ]; then
    if grep -qF 'g_A = ((uint32_t)4294967295u);' "$C"; then
        pass "u32.max_value() lowers to its folded value"
    else
        bad "no folded value for g_A"
        grep -n 'g_A' "$C" >&2 || true
    fi
    if grep -qF 'g_B = ((int32_t)(-2147483647 - 1));' "$C"; then
        pass "i32.min_value() lowers to its folded value"
    else
        bad "no folded value for g_B"
        grep -n 'g_B' "$C" >&2 || true
    fi
    if grep -qF 'g_C = ((uint64_t)18446744073709551615ull);' "$C"; then
        pass "u64.max_value() lowers to its folded value"
    else
        bad "no folded value for g_C"
        grep -n 'g_C' "$C" >&2 || true
    fi
    if grep -qF 'g_D = ((uint8_t)255u);' "$C"; then
        pass "u8.max_value() lowers to its folded value"
    else
        bad "no folded value for g_D"
        grep -n 'g_D' "$C" >&2 || true
    fi
    if grep -qF 'g_E = ((uint8_t)0u);' "$C"; then
        pass "u8.min_value() lowers to its folded value"
    else
        bad "no folded value for g_E"
        grep -n 'g_E' "$C" >&2 || true
    fi
    if grep -qF 'g_G = ((uint32_t)2147483647u);' "$C"; then
        pass "a folded bound inside a larger constant expression folds too"
    else
        bad "no folded value for g_G"
        grep -n 'g_G' "$C" >&2 || true
    fi
    if grep -qE 'max_value|min_value' "$C"; then
        bad "the emitted C still names a min_value/max_value intrinsic"
        grep -nE 'max_value|min_value' "$C" >&2 || true
    else
        pass "the emitted C has no min_value/max_value call left"
    fi
    if grep -qE '^static const [^=]*g_[A-G] = sc_[A-Za-z0-9_]+\(' "$C"; then
        bad "a file-scope const initialiser is a helper call"
        grep -nE '^static const [^=]*g_[A-G] = sc_' "$C" >&2 || true
    else
        pass "no file-scope const initialiser is a helper call"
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
    printf 'SKIP ok_const_int_bound: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/mm.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/mm" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 127 ]; then
        pass "program exits 127 (reads the folded bounds)"
    else
        bad "program exit $rc, wanted 127 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

# An ordinary user call in a const initialiser is still refused, by name.
cat >"$TMP/call.craft" <<'SC'
fn f(x: i32) -> i32 { return x; }
const X: i32 = f(5);
fn main() -> i32 { return X; }
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_call" \
    "$TMP/call.craft" -o "$TMP/call" >"$TMP/call.out" 2>"$TMP/call.err" || rc=$?
if [ "$rc" -ne 0 ] &&
    grep -qF "the call to 'f' in a file-scope initialiser is not a constant expression (C99 6.6p7)" "$TMP/call.err"; then
    pass "a user call in a const initialiser is still refused by name"
else
    bad "user call refusal: rc=$rc, said $(tr '\n' ' ' <"$TMP/call.err")"
fi

exit "$fail"
