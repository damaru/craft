#!/bin/sh
# Native slice n14: slice indexing and slicing are checked.
#
# A slice built by a range index keeps its length, so an index at or past that
# length traps with the source position instead of reading past the end.  The
# same program with an in-bounds index exits 0.  The check is in the generated
# C and the runtime, not an NDEBUG assertion, so it also runs in a release
# build.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_bounds)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_bounds: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_bounds: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/oob.craft" <<'EOF'
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[0..2];
    return s[3];
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/oob-build" "$TMP/oob.craft" -o "$TMP/oob" \
    >"$TMP/oob-build.out" 2>"$TMP/oob-build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "oob program builds"
else
    bad "oob build exited $rc: $(tr '\n' ' ' <"$TMP/oob-build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/oob" >"$TMP/oob.out" 2>"$TMP/oob.err" || rc=$?
    if [ "$rc" -eq 134 ]; then
        pass "oob program aborts with 134"
    else
        bad "oob program exit $rc, wanted 134"
    fi
    if grep -q '^craft trap: index 3 out of bounds for length 2' "$TMP/oob.err"; then
        pass "trap names the index and the slice length"
    else
        bad "trap line missing: $(tr '\n' ' ' <"$TMP/oob.err")"
    fi
    if grep -q 'oob\.craft:4:' "$TMP/oob.err"; then
        pass "trap names the source position"
    else
        bad "trap position missing: $(tr '\n' ' ' <"$TMP/oob.err")"
    fi
fi

cat >"$TMP/ok.craft" <<'EOF'
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[0..2];
    const x: i32 = s[1];
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/ok-build" "$TMP/ok.craft" -o "$TMP/ok" \
    >"$TMP/ok-build.out" 2>"$TMP/ok-build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "in-bounds program builds"
else
    bad "in-bounds build exited $rc: $(tr '\n' ' ' <"$TMP/ok-build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/ok" >"$TMP/ok.out" 2>"$TMP/ok.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "in-bounds program exits 0"
    else
        bad "in-bounds program exit $rc"
    fi
fi

exit "$fail"
