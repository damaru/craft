#!/bin/sh
# A slice's `.len` is a synthesised member, not a declaration field: it must
# lower to the width the slice already carries, and to a constant for an array.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_slice_len)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_slice_len: %s\n' "$1"; }
bad() { printf 'FAIL ok_slice_len: %s\n' "$1" >&2; fail=1; }

cat >"$TMP/len.craft" <<'EOF'
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    const s: []i32 = a[1..3];
    const n: i32 = a.len as i32;
    const m: i32 = s.len as i32;
    io.printf("%d %d %d\n", n, m, s[0]);
    return 0;
}
EOF

sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy "$TMP/len.craft" -o "$TMP/len" >"$TMP/build.log" 2>&1 \
    || { bad "craft build failed: $(tr '\n' ' ' <"$TMP/build.log")"; exit 1; }
pass "craft build exits 0"

rc=0
sc_cmd 30 "$TMP/len" >"$TMP/out" 2>&1 || rc=$?
[ "$rc" -eq 0 ] && pass "program exits 0" || bad "program exit $rc"

want="4 2 20"
got=$(cat "$TMP/out")
[ "$got" = "$want" ] && pass "stdout matches exactly" \
    || bad "stdout [$got], wanted [$want]"

exit "$fail"
