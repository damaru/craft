#!/bin/sh
# M10d: end-to-end `craft test` CLI driver (TAP 13, --filter, isolated crash handling).
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m10-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/ok_tests.craft" <<'EOF'
fn add(a: i32, b: i32) -> i32 { return a + b; }

test "add_basic" {
    const r: i32 = add(2, 3);
    if r != 5 { trap("add_basic failed"); }
}

test "add_zero" {
    const r: i32 = add(7, 0);
    if r != 7 { trap("add_zero failed"); }
}
EOF

cat >"$TMP/fail_test.craft" <<'EOF'
test "will_trap" {
    trap("boom");
}
EOF

# 1. Passing tests -> exit 0 + TAP 13 output
out=$("$CRAFT" test --out-dir "$TMP/o1" "$TMP/ok_tests.craft")
printf '%s\n' "$out" | grep -q '^TAP version 13$' || { echo "missing TAP header: $out" >&2; exit 1; }
printf '%s\n' "$out" | grep -q '^1\.\.2$' || { echo "expected 1..2: $out" >&2; exit 1; }
printf '%s\n' "$out" | grep -q '^ok 1 ' || { echo "missing ok 1: $out" >&2; exit 1; }
printf '%s\n' "$out" | grep -q '^ok 2 ' || { echo "missing ok 2: $out" >&2; exit 1; }

# 2. --filter selects a subset -> 1..1
out_f=$("$CRAFT" test --out-dir "$TMP/o2" --filter add_zero "$TMP/ok_tests.craft")
printf '%s\n' "$out_f" | grep -q '^1\.\.1$' || { echo "expected 1..1 for filter: $out_f" >&2; exit 1; }

# 3. Trapping test -> isolated child aborts, runner prints not ok and exits 1
set +e
out_fail=$("$CRAFT" test --out-dir "$TMP/o3" "$TMP/fail_test.craft" 2>/dev/null)
rc=$?
set -e
[ "$rc" -eq 1 ] || { echo "expected exit 1 on trapping test, got $rc: $out_fail" >&2; exit 1; }
printf '%s\n' "$out_fail" | grep -q '^not ok 1 ' || { echo "missing not ok 1: $out_fail" >&2; exit 1; }

exit 0
