#!/bin/sh
# ISS-164: a file-scope aggregate initialiser is a constant expression.
#
# `var g: P = P { x: 7 };` used to lower the literal to a compound literal
# (`static sc_T1P g_g = ((sc_T1P){ .x = 7 });`), and C99 6.6p7 requires an
# object with static storage duration to be initialised by a constant
# expression -- a compound literal is not one, so the C compiler reported
# "initializer element is not constant [-Wpedantic]".  A compound literal in
# an *element* of the file-scope brace list is rejected the same way, so the
# flattening has to be recursive: the fixture nests a struct inside a struct
# and an array inside a struct, plus a tuple global (whose braces come from a
# typedef, not a compound literal).
#
# The emitted declarations must read `= { ... }`, the C compiler must accept
# them under -Wpedantic -Werror without that warning, and the program must
# read back the values it wrote (exit 17 = 7 + 3 + 7).
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_global_agg_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_global_aggregate_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_global_aggregate_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/gi.craft" <<'EOF'
struct P { x: i32 }
struct Q { p: P, a: [2]i32 }

var g: P = P { x: 7 };
var h: Q = Q { p: P { x: 3 }, a: [4, 5] };
var t: (i32, i32) = (1, 2);

fn main() -> i32 {
    // Reading a `var` global is unsafe (§6.4, E401).
    var v: i32 = 0;
    unsafe { v = g.x + h.p.x + g.x + t.0 - 1; }
    return v;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/gi.craft" -o "$TMP/gi" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/gi.c
if [ -f "$C" ]; then
    if grep -qF 'g_g = { .x = 7 };' "$C"; then
        pass "a struct global uses the brace initialiser form"
    else
        bad "no 'g_g = { .x = 7 };' in the emitted C"
        grep -n 'g_g' "$C" >&2 || true
    fi
    if grep -qF 'g_h = { .p = { .x = 3 }, .a = {' "$C"; then
        pass "a nested literal flattens recursively"
    else
        bad "the nested literal is not flattened"
        grep -n 'g_h' "$C" >&2 || true
    fi
    if grep -qF 'g_t = { .f0 =' "$C"; then
        pass "a tuple global uses the brace form"
    else
        bad "no brace-form tuple global"
    fi
    # The declaration the complaint was about: a compound literal at file
    # scope.  None may remain.
    if grep -E '^static [^=]*g_[a-z]+ = \(\(.*\)\{' "$C" >/dev/null; then
        bad "a file-scope initialiser is still a compound literal"
        grep -nE '^static [^=]*g_[a-z]+ = \(\(' "$C" >&2 || true
    else
        pass "no file-scope initialiser is a compound literal"
    fi

    # -Wpedantic is what diagnoses a non-constant initializer element, so
    # -Werror turns the old output into a hard failure here.
    cc=${CC:-cc}
    rc=0
    sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
        -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
        -c "$C" -o "$TMP/gi.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "$cc accepts the emitted C under -Wpedantic -Werror"
    else
        bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
    fi
else
    bad "no generated C at $C"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/gi" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 17 ]; then
        pass "program exits 17 (the globals hold 7, 3 and 7)"
    else
        bad "program exit $rc, wanted 17 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
