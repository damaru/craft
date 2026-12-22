#!/bin/sh
# Native slice: a float-to-integer `as` traps instead of casting in C (LE-C4).
#
# language.md §4.8: "f32, f64 -> integer type: truncated toward zero; a NaN, or
# a truncated value outside the target's range, traps at run time", and the
# lowering note says the generated code tests the value first because C99
# 6.3.1.4p1 leaves that conversion undefined.  chelp_f2i does exactly that, but
# neither emitter ever called it: ex_cast (emit_expr.c) only reached
# chelp_cast_int when *both* kinds were integers, and emit_index_expr.c's copy
# had the same hole, so `3.0e9 as i32` was emitted as `((int32_t)(x))`.
#
# The in-range program also covers the second emitter: a cast inside an index
# is emitted by emit_index_expr.c's sub(), not by emit_expr.c.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_f2i)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_float_to_int: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_float_to_int: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/inrange.craft" <<'EOF'
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    var f: f64 = 3.75;
    var i: i32 = f as i32;
    io.printf("%d %d\n", i, a[f as i32]);
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/inrange.craft" -o "$TMP/inrange" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "in-range float to int builds"
else
    bad "build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/inrange" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    got=$(tr '\n' ' ' <"$TMP/run.out")
    if [ "$rc" -eq 0 ] && [ "$got" = "3 40 " ]; then
        pass "truncation toward zero, in an expression and in an index"
    else
        bad "exit $rc, stdout '$got', wanted '3 40 '"
    fi

    C=$TMP/build/inrange.c
    if [ -f "$C" ] && [ "$(grep -c 'sc_H3f2i' "$C")" -ge 2 ]; then
        pass "both the value and the index conversion call the f2i helper"
    else
        bad "the emitted C does not call sc_H3f2i on both paths"
    fi
fi

# A truncated value outside the target's range, and a NaN, both trap.
cat >"$TMP/big.craft" <<'EOF'
fn main() -> i32 {
    var f: f64 = 3.0e9;
    var i: i32 = f as i32;
    return i;
}
EOF
cat >"$TMP/nan.craft" <<'EOF'
fn main() -> i32 {
    var z: f64 = 0.0;
    var f: f64 = z / z;
    var i: i32 = f as i32;
    return i;
}
EOF

for t in big nan; do
    rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build-$t" \
        "$TMP/$t.craft" -o "$TMP/$t" >"$TMP/$t.out" 2>"$TMP/$t.err" || rc=$?
    if [ "$rc" -ne 0 ]; then
        bad "$t.craft did not build: $(tr '\n' ' ' <"$TMP/$t.err")"
        continue
    fi
    rc=0
    sc_cmd 30 "$TMP/$t" >"$TMP/$t.run.out" 2>"$TMP/$t.run.err" || rc=$?
    if [ "$rc" -ne 0 ] && grep -q 'craft trap' "$TMP/$t.run.err"; then
        pass "$t conversion traps"
    else
        bad "$t exit $rc, stderr '$(tr '\n' ' ' <"$TMP/$t.run.err")', wanted a trap"
    fi
done

exit "$fail"
