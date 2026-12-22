#!/bin/sh
# Native slice: the C-style `for` step is part of the loop.
#
# `for (i = 0; i < 5; i = i + 1)` used to lose its step: the HIR had no slot
# for it and the emitter produced a `while` with no increment, so `continue`
# (and, in fact, every iteration) could loop forever.  The step now lives in
# the emitted C for-clause, which is exactly where `continue` expects it.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_for_step)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_for_step: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_for_step: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/step.craft" <<'EOF'
fn main() -> i32 {
    var i: i32 = 0;
    var s: i32 = 0;
    for (i = 0; i < 5; i = i + 1) {
        if i == 2 { continue; }
        s = s + i;
    }
    return s;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/step.craft" -o "$TMP/step" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "for with a step builds"
else
    bad "build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/step" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 8 ]; then
        pass "continue still runs the step (exit 8)"
    else
        bad "program exit $rc, wanted 8 (step skipped after continue?)"
    fi
fi

exit "$fail"
