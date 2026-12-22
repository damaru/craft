#!/bin/sh
# Native slice: an array literal whose elements are struct literals.
#
# `var a: [2]P = [P { .. }, P { .. }]` checked clean but had no lowering: the
# element renderer (emit_index_expr.c's `sub`) claimed scalars and aggregates
# but not HX_STRUCTLIT, so emit_agg_init failed halfway through the brace
# initialiser and the unit dropped to E600-slice.  The program must build, run
# and exit 5 (a[0].x + a[1].y).
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_struct_array)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_struct_array: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_struct_array: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/arr.craft" <<'SC'
struct P { x: i32, y: i32 }

fn main() -> i32 {
    var a: [2]P = [P { x: 1, y: 2 }, P { x: 3, y: 4 }];
    return a[0].x + a[1].y;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/arr.craft" \
    -o "$TMP/arr" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

if [ -x "$TMP/arr" ]; then
    pass "binary written"
else
    bad "no executable at $TMP/arr"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/arr" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 5 ]; then
        pass "program exits 5 (array of struct literals)"
    else
        bad "program exit $rc, wanted 5 (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
fi

exit "$fail"
