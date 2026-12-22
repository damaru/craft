#!/bin/sh
# Native slice: a labelled `continue` reaches the named outer loop.
#
# `continue outer;` from an inner loop must resume the outer loop, not the
# innermost one, and `break outer;` must leave both loops.  Both were once
# either E600-slice or silently degraded to the unlabelled keyword because the
# HIR builder dropped the label.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_labelled)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_labelled_continue: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_labelled_continue: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/cont.craft" <<'EOF'
fn main() -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var s: i32 = 0;
    outer: while i < 3 {
        i = i + 1;
        j = 0;
        while j < 3 {
            j = j + 1;
            if j == 2 { continue outer; }
            s = s + 1;
        }
    }
    return s;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/cont-build" "$TMP/cont.craft" -o "$TMP/cont" \
    >"$TMP/cont.out" 2>"$TMP/cont.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "labelled continue builds"
else
    bad "labelled continue build exited $rc: $(tr '\n' ' ' <"$TMP/cont.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/cont" >"$TMP/cont-run.out" 2>"$TMP/cont-run.err" || rc=$?
    if [ "$rc" -eq 3 ]; then
        pass "continue outer resumes the outer loop (exit 3)"
    else
        bad "labelled continue program exit $rc, wanted 3"
    fi
fi

cat >"$TMP/brk.craft" <<'EOF'
fn main() -> i32 {
    var i: i32 = 0;
    var s: i32 = 0;
    outer: while i < 3 {
        i = i + 1;
        var j: i32 = 0;
        while j < 3 {
            j = j + 1;
            if j == 2 { break outer; }
            s = s + 1;
        }
    }
    return s;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/brk-build" "$TMP/brk.craft" -o "$TMP/brk" \
    >"$TMP/brk.out" 2>"$TMP/brk.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "labelled break builds"
else
    bad "labelled break build exited $rc: $(tr '\n' ' ' <"$TMP/brk.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/brk" >"$TMP/brk-run.out" 2>"$TMP/brk-run.err" || rc=$?
    if [ "$rc" -eq 1 ]; then
        pass "break outer leaves both loops (exit 1)"
    else
        bad "labelled break program exit $rc, wanted 1"
    fi
fi

exit "$fail"
