#!/bin/sh
# ISS-193: a folded top-level const lowers to its value, not a helper call.
#
# The reported symptom is "an item-level const initialiser that needs a
# trapping helper emits a call in a static initialiser".  It still reproduces,
# but not through a user call or a trap: `const X: i32 = 10 / 2;` was accepted
# by the checker (the CT stage folded it to 5) and lowered to
# `static const int32_t g_X = sc_H3divGP3i32E(...)`, which gcc rejects with
# "initializer element is not constant".  The same holds for `%`, shifts and a
# narrowing cast, because the run-time lowering of those operations is a
# checked helper call.  Literals, `+ - *` and wrapping arithmetic stayed
# constant expressions, which is why the gap was narrow.
#
# A top-level `const` is a compile-time constant and the CT stage already holds
# its folded value, so emit_global writes that scalar value (integer, bool or
# char) as the C constant expression; aggregates and str keep the expression
# path (a compound literal would not be a constant expression either, but the
# brace-initialiser path handles aggregates already).
#
# The emitted declarations must contain no helper call, compile under gcc and
# clang with -Wpedantic -Werror and run for exit 58 = 5+8+44+1+0.  The two
# refusals the earlier work added stay: a user call in a const initialiser is
# the precise C99 6.6p7 message, and a trapping expression (`1/0`) is a
# compile-time E601.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_folded_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_folded_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_folded_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/csc.craft" <<'SC'
const X: i32 = 10 / 2;
const Y: i32 = 1 << 3;
const Z: u8 = 200;
const W: u8 = Z + 100;
const Q: i32 = 10 % 3;

fn main() -> i32 {
    return X + Y + (W as i32) + Q + ((Z as i32) - 200);
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/csc.craft" -o "$TMP/csc" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/csc.c
if [ -f "$C" ]; then
    if grep -qF 'g_X = ((int32_t)5);' "$C"; then
        pass "a division const lowers to its folded value"
    else
        bad "no 'g_X = ((int32_t)5);' in the emitted C"
        grep -n 'g_X' "$C" >&2 || true
    fi
    if grep -qF 'g_Y = ((int32_t)8);' "$C"; then
        pass "a shift const lowers to its folded value"
    else
        bad "no 'g_Y = ((int32_t)8);' in the emitted C"
        grep -n 'g_Y' "$C" >&2 || true
    fi
    if grep -qF 'g_W = ((uint8_t)44u);' "$C"; then
        pass "a wrapping u8 const lowers to its folded value"
    else
        bad "no 'g_W = ((uint8_t)44u);' in the emitted C"
        grep -n 'g_W' "$C" >&2 || true
    fi
    if grep -qE '^static const .*g_[A-Z] = sc_[A-Z0-9]+\(' "$C"; then
        bad "a file-scope const initialiser is still a helper call"
        grep -nE '^static const .*g_[A-Z] = sc_' "$C" >&2 || true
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
    printf 'SKIP ok_const_folded_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/csc.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/csc" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 58 ]; then
        pass "program exits 58 (reads the folded constants)"
    else
        bad "program exit $rc, wanted 58 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

# A user function call is still refused by the C99 6.6p7 rule, by name.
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
    pass "a user call in a const initialiser is refused by name"
else
    bad "user call refusal: rc=$rc, said $(tr '\n' ' ' <"$TMP/call.err")"
fi

# A trapping subexpression is a compile-time error, not a lowered trap call.
cat >"$TMP/div0.craft" <<'SC'
const X: i32 = 1 / 0;
fn main() -> i32 { return X; }
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_div0" \
    "$TMP/div0.craft" -o "$TMP/div0" >"$TMP/div0.out" 2>"$TMP/div0.err" || rc=$?
if [ "$rc" -ne 0 ] && grep -qF 'E601' "$TMP/div0.err"; then
    pass "a division by zero in a const initialiser is E601"
else
    bad "division by zero: rc=$rc, said $(tr '\n' ' ' <"$TMP/div0.err")"
fi

exit "$fail"
