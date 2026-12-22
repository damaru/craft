#!/bin/sh
# Native slice: or-patterns in a match arm.
#
# `2 | 3 => ...` checked clean but had no lowering: emit_match.c's
# pat_supported claimed wildcard, binding, literal, range and variant patterns
# only, so an HP_OR arm dropped the unit to E600-slice.  An or-pattern over
# tests that bind nothing lowers to a `||` chain over the scrutinee
# temporary.  The program must build, run and exit 60, which needs every arm
# (two literal sets, two range sets and the default) to take the right path,
# in statement position and in value position.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_or_pattern)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_or_pattern: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_or_pattern: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/orpat.craft" <<'SC'
fn classify(n: i32) -> i32 {
    match n {
        1 | 2 | 3 => { return 10; },
        4..=6 | 9 => { return 20; },
        _ => { return 0; },
    }
}

fn classify_value(n: i32) -> i32 {
    var r: i32 = match n {
        1 | 2 | 3 => 10,
        4..=6 | 9 => 20,
        _ => 0,
    };
    return r;
}

fn main() -> i32 {
    return classify(2) + classify(5) + classify(9) + classify(7) +
           classify_value(3);
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/orpat.craft" \
    -o "$TMP/orpat" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

if [ -x "$TMP/orpat" ]; then
    pass "binary written"
else
    bad "no executable at $TMP/orpat"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/orpat" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 60 ]; then
        pass "program exits 60 (literal sets, range sets, default, value position)"
    else
        bad "program exit $rc, wanted 60 (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
fi

exit "$fail"
