#!/bin/sh
# ISS-190(b): a call as an array-literal element.
#
# `var a: [2]i32 = [f(1), f(2)];` checked clean and then stopped in lowering
# with "E600-slice: the array initialiser of 'l_a' is not lowerable yet", even
# though `int a[2] = { f(1), f(2) };` is ordinary C.  The array-literal
# renderer (emit_index_expr.c's `sub`) claims scalars, casts, binaries and
# aggregates but had no HX_CALL arm, so the element did not render and
# emit_agg_init failed.
#
# A call is legal C as a *local* brace-initialiser element, so `sub` now
# delegates HX_CALL to the general expression dispatcher.  At file scope the
# same call must stay an error -- a global initialiser has to be a constant
# expression (C99 6.6p7) -- and err_file_scope_call.sh covers that half.
#
# The fixture puts calls in an array literal, in the array field of a struct
# literal and in a tuple literal, checks the emitted declarations are brace
# lists holding the calls, compiles the C with gcc and clang under -Wpedantic
# -Werror and runs it: exit 32 = 2 + 4 + 10 + 16.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_array_call_elem)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_array_call_elem: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_array_call_elem: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/call.craft" <<'SC'
fn twice(x: i32) -> i32 { return x + x; }

struct S { a: [2]i32, n: i32 }

fn main() -> i32 {
    var a: [2]i32 = [twice(1), twice(2)];
    var s: S = S { a: [twice(3), twice(4)], n: twice(5) };
    var t: ([2]i32, i32) = ([twice(6), twice(7)], twice(8));
    return a[0] + a[1] + s.n + t.1;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/call.craft" -o "$TMP/call" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/call.c
if [ -f "$C" ]; then
    if grep -qF 'l_a[2] = { sc_F5twice(((int32_t)1)), sc_F5twice(((int32_t)2)) };' "$C"; then
        pass "a call element is written into the brace list"
    else
        bad "the array of calls is not a brace list of calls"
        grep -n 'l_a' "$C" >&2 || true
    fi
    if grep -qF '.a = { sc_F5twice(((int32_t)3)), sc_F5twice(((int32_t)4)) }, .n = sc_F5twice(((int32_t)5)) }' "$C"; then
        pass "a call element of an array field is an initialiser element"
    else
        bad "the call element of the array field is missing"
        grep -n 'l_s' "$C" >&2 || true
    fi
    if grep -qF '.f0 = { sc_F5twice(((int32_t)6)), sc_F5twice(((int32_t)7)) }, .f1 = sc_F5twice(((int32_t)8)) }' "$C"; then
        pass "a call element of a tuple field is an initialiser element"
    else
        bad "the call element of the tuple field is missing"
        grep -n 'l_t' "$C" >&2 || true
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
    printf 'SKIP ok_array_call_elem: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/call.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/call" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 32 ]; then
        pass "program exits 32 (every call element ran once)"
    else
        bad "program exit $rc, wanted 32 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
