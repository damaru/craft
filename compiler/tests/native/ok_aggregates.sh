#!/bin/sh
# Native slice n07: aggregates.
#
# Covers struct construction, a field read and write, a `match` on an enum
# with payloads and a `_` arm, an array element read, and a tuple-field read.
#
# xfail: aggregates are not lowered yet.  The N0 emitter (n04/n05) handles
# scalars, calls and control flow only; structs, arrays, tuples, enums and
# `match` arrive in N1 (n10-n13).  Until then `safec build` must fail cleanly
# with E600-slice rather than crash or emit invalid C, and that is what this
# script asserts.  When the lowering lands the same program is built, run and
# checked against exit status 28.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch native_agg)
sc_trap_rm "$TMP"
sc_need_safec

fail=0
pass() { printf 'PASS ok_aggregates: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_aggregates: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/agg.sc" <<'EOF'
struct Point { x: i32, y: i32 }
enum Shape { Dot, Circle(i32), Rect(i32, i32) }

fn area(s: Shape) -> i32 {
    return match s {
        Shape.Circle(r) => r * r,
        Shape.Rect(w, h) => w * h,
        _ => 0,
    };
}

fn main() -> i32 {
    var p: Point = Point { x: 2, y: 5 };
    p.y = p.y + 3;
    var a: [3]i32 = [4, 6, 8];
    var t: (i32, i32) = (1, 2);
    return p.x + p.y + a[1] + t.0 + t.1 + area(Shape.Circle(3));
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --build-dir "$TMP/build" "$TMP/agg.sc" -o "$TMP/agg" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -eq 1 ] && grep -q 'E600-slice' "$TMP/build.err"; then
    printf 'XFAIL ok_aggregates: aggregates not lowered yet (E600-slice)\n'
    exit 0
fi

if [ "$rc" -ne 0 ]; then
    bad "safec build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi

pass "safec build exits 0"
if [ -x "$TMP/agg" ]; then
    pass "binary written"
else
    bad "no executable at $TMP/agg"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/agg" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 28 ]; then
        pass "program exits 28 (struct, field write, enum match, array, tuple)"
    else
        bad "program exit $rc, wanted 28 (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
    if [ ! -s "$TMP/run.out" ]; then
        pass "program stdout is empty"
    else
        bad "unexpected stdout: $(tr '\n' ' ' <"$TMP/run.out")"
    fi
fi

exit "$fail"
