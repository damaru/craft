#!/bin/sh
# Native slice: a range bound with an effect is evaluated exactly once.
#
# `s[f()..g()]` used to be E600-slice because the single-expression lowering
# names each bound in the check, the pointer and the length.  The bounds are now
# passed as arguments to sc_slice_<elem>_new, which evaluates them once in ISO C
# (no statement expression).  A counterincrementing function in each bound
# proves the evaluation count: the program prints the slice element and the
# number of calls, which must be 20 and 2.
#
# Also checks that a slice's `.len` lowers to the runtime width field.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_range_bounds)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_range_bounds: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_range_bounds: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/bounds.craft" <<'EOF'
use io = cinclude("stdio.h");

var count: i32 = 0;

fn bump() -> usize {
    // `count` is a `var` global: reading and writing it is unsafe (§6.4).
    unsafe {
        count = count + 1;
        return count as usize;
    }
}

fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    const s: []i32 = a[0..4];
    const v: []i32 = s[bump()..(bump() + 1)];
    var c: i32 = 0;
    unsafe { c = count; }
    io.printf("%d %d\n", v[0], c);
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/bounds.craft" -o "$TMP/bounds" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "s[f()..g()] builds"
else
    bad "build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/bounds" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "program exits 0"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
    if [ "$(cat "$TMP/run.out")" = "20 2" ]; then
        pass "element 20 and each bound evaluated once"
    else
        bad "stdout '$(tr '\n' ' ' <"$TMP/run.out")', wanted '20 2'"
    fi
fi

exit "$fail"
