#!/bin/sh
# LE-H10: `str` equality is the runtime helper, not a C `==`.
#
# `str` lowers to a two-word struct (`sc_str`), so `((a) == (b))` was a C
# *struct* comparison: not pointer equality and not even valid C99, which is
# why the emitted C did not compile at all for `match s { "abc" => ... }`.  The
# language compares the bytes, which is `sc_str_eq`.  The case asserts on the
# emitted text as well as on the run, so a regression cannot pass by accident
# of a permissive compiler.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_str_match)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_str_match: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_str_match: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/sm.craft" <<'EOF'
use io = cinclude("stdio.h");

fn pick(s: str) -> i32 {
    match s {
        "abc" => { return 1; }
        "ab" => { return 2; }
        "" => { return 3; }
        _ => { return 0; }
    }
}

fn main() -> i32 {
    var lit: str = "abc";
    var short: str = "ab";
    var empty: str = "";
    var other: str = "abcd";
    io.printf("%d %d %d %d\n", pick(lit), pick(short), pick(empty), pick(other));
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/sm.craft" -o "$TMP/sm" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -f "$TMP/build/sm.c" ]; then
    if grep -q 'sc_str_eq(' "$TMP/build/sm.c"; then
        pass "emitted C compares strings with sc_str_eq"
    else
        bad "emitted C has no sc_str_eq call"
    fi
    if grep -qE '\)\s*==\s*\(' "$TMP/build/sm.c"; then
        bad "emitted C still compares structs with =="
    else
        pass "emitted C has no struct comparison"
    fi
else
    bad "no generated C at $TMP/build/sm.c"
fi

if [ -x "$TMP/sm" ]; then
    rc=0
    sc_cmd 30 "$TMP/sm" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "program exits 0"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
    if [ "$(cat "$TMP/run.out")" = "1 2 3 0" ]; then
        pass "each literal arm is taken by its own string"
    else
        bad "stdout was [$(cat "$TMP/run.out")]"
    fi
else
    bad "no executable at $TMP/sm"
fi

exit "$fail"
