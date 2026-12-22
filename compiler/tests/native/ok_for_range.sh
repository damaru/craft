#!/bin/sh
# Native slice: `for i in lo..hi` evaluates each bound once and cannot
# overflow at the last value (LE-H6).
#
# The range form used to be emitted as `for (T x = lo; x < hi; x++)`, with
# `hi` as a C expression: a call or a mutation inside the bound was
# re-evaluated on every iteration, so the trip count depended on the loop's
# own effects.  For `..=` the shape was `x <= hi`, and at `T::MAX` the step
# `x++` overflowed before the comparison could stop it -- undefined in C, and
# in practice either an endless loop or a miscompile at -O2.
#
# The bounds are hoisted into locals now (in source order, once), and the
# inclusive form keeps its state update in the C for's third clause, where
# both `continue` and a labelled `goto` reach it, and stops updating `x` once
# it holds the last value.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_for_range)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_for_range: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_for_range: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/range.craft" <<'EOF'
use io = cinclude("stdio.h");

var calls: i32 = 0;

fn bound() -> i32 {
    // `calls` is a `var` global: reading and writing it is unsafe (§6.4).
    unsafe {
        calls = calls + 1;
        return 3;
    }
}

fn main() -> i32 {
    var s: i32 = 0;
    for i in 0..bound() {
        s = s + 1;
    }
    var c: i32 = 0;
    unsafe { c = calls; }
    io.printf("%d %d ", s, c);

    /* The inclusive form at the maximum value: exactly one iteration, and no
       step past it. */
    var n: i32 = 0;
    for i in 2147483647..=2147483647 {
        n = n + 1;
    }
    io.printf("%d ", n);

    /* continue reaches the step and break leaves the loop. */
    var t: i32 = 0;
    for i in 0..=5 {
        if i == 2 { continue; }
        if i == 4 { break; }
        t = t + i;
    }
    io.printf("%d ", t);

    /* An empty inclusive range runs no body. */
    var lo: i32 = 5;
    var hi: i32 = 3;
    var e: i32 = 0;
    for i in lo..=hi {
        e = e + 1;
    }
    io.printf("%d ", e);

    /* The half-open form still counts from lo to hi - 1. */
    var h: i32 = 0;
    for i in 2147483640..2147483647 {
        h = h + 1;
    }
    io.printf("%d\n", h);
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/range.craft" -o "$TMP/range" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "range loops build"
else
    bad "build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/range" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    got=$(tr '\n' ' ' <"$TMP/run.out")
    if [ "$rc" -eq 0 ] && [ "$got" = "3 1 1 4 0 7 " ]; then
        pass "bound evaluated once, inclusive end at i32::MAX, continue/break"
    else
        bad "exit $rc, stdout '$got', wanted '3 1 1 4 0 7 '"
    fi

    C=$TMP/build/range.c
    if [ -f "$C" ] && grep -q 'for (int32_t l_i = t_' "$C"; then
        pass "the bounds are hoisted into locals"
    else
        bad "the emitted loop does not start the induction variable from a temp"
    fi
fi

exit "$fail"
