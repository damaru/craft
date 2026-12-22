#!/bin/sh
# Native slice n07: a whole program end to end.
#
# The slice emits C, links libcraft.a and runs the result.  This case covers
# the N0 feature set only: integer arithmetic and assignment, a function call,
# if/else, while, and `for i in 0..n`.  The program returns a value that is
# the process exit status, so the final assertion checks every step at once.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_hello)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_hello: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_hello: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/hello.craft" <<'EOF'
fn add(a: i32, b: i32) -> i32 { return a + b; }

fn main() -> i32 {
    var x: i32 = 3;
    x = x * 2 + 1;
    if x > 6 {
        x = x + add(2, 3);
    } else {
        x = 0;
    }
    var w: i32 = 0;
    while w < 4 {
        w = w + 1;
    }
    var s: i32 = 0;
    for i in 0..5 {
        s = s + i;
    }
    return x + w + s;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/hello.craft" -o "$TMP/hello" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -x "$TMP/hello" ]; then
    pass "binary written"
else
    bad "no executable at $TMP/hello"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/hello" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 26 ]; then
        pass "program exits 26 (arithmetic, call, if/else, while, for)"
    else
        bad "program exit $rc, wanted 26 (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
    if [ ! -s "$TMP/run.out" ]; then
        pass "program stdout is empty"
    else
        bad "unexpected stdout: $(tr '\n' ' ' <"$TMP/run.out")"
    fi
fi

exit "$fail"
