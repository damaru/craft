#!/bin/sh
# M10d: end-to-end `craft test` CLI driver (TAP 13, --filter, isolated crash handling).
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m10-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
fail_m10() { echo "FAIL m10_test_cmd: $*" >&2; exit 1; }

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

# 4. std/test macros + Location capture, multi-failure records, skip, seed,
#    require-trap, --no-isolate and millisecond --test-timeout end to end.
cat >"$TMP/std_test.craft" <<'EOF'
use t = include(std/test.craft);
fn main() -> i32 { trap("unit main must not run under craft test"); }
test "ok passes" {
    if !t.expect(1 + 1 == 2, "math") { trap("expect failed"); }
    if !t.expect_eq(3, 3) { trap("expect_eq failed"); }
    if !t.expect_ne(3, 4) { trap("expect_ne failed"); }
    if !t.expect_str_eq("abc", "abc") { trap("str_eq failed"); }
    const no: Option(i32) = None;
    if !t.expect_none(no) { trap("expect_none failed"); }
    const some: Option(i32) = Some(7);
    if t.require_some(some) != 7 { trap("require_some failed"); }
    const okr: Result(i32, i32) = Ok(9);
    if t.require_ok(okr) != 9 { trap("require_ok failed"); }
    const errr: Result(i32, i32) = Err(8);
    if t.require_err(errr) != 8 { trap("require_err failed"); }
    if t.seed() != 123456 { trap("seed not wired"); }
}
test "ok skips" { t.skip("no network"); }
test "fails multiple" {
    const a: [3]u8 = [1, 2, 3];
    const b: [3]u8 = [1, 2, 4];
    const _ = t.expect_eq(1, 2);
    const _ = t.expect_str_eq("abc", "abd");
    const _ = t.expect_bytes_eq(a[..], b[..]);
    const some: Option(i32) = Some(7);
    const _ = t.expect_none(some);
    t.fail("explicit failure");
}
test "fails require" { t.require_eq(3, 4); }
test "timeout case" { while true { const _ = 1; } }
EOF

STDSCI="$TMP/stdsci"
o=$("$CRAFT" test --test-seed=123456 --filter 'ok ' --sci-dir "$STDSCI" \
    --out-dir "$TMP/o_s1" "$TMP/std_test.craft")
printf '%s\n' "$o" | grep -q '^1\.\.2$' || fail_m10 "pass plan: $o"
printf '%s\n' "$o" | grep -q '^ok 1 - ok passes$' || fail_m10 "pass record: $o"
printf '%s\n' "$o" | grep -q '^ok 2 - ok skips # SKIP no network$' || fail_m10 "skip record: $o"
printf '%s\n' "$o" | grep -q '^# passed 1, failed 0, crashed 0, skipped 1, not run 0$' || fail_m10 "summary: $o"

set +e
o=$("$CRAFT" test --filter 'fails ' --sci-dir "$STDSCI" \
    --out-dir "$TMP/o_s2" "$TMP/std_test.craft" 2>/dev/null)
rc=$?
set -e
[ "$rc" -eq 1 ] || fail_m10 "multi-failure exit $rc: $o"
printf '%s\n' "$o" | grep -q '^not ok 1 - fails multiple$' || fail_m10 "multi record: $o"
printf '%s\n' "$o" | grep -q '^# .*std_test\.craft:[0-9][0-9]*: expected 2, got 1$' || fail_m10 "eq line: $o"
printf '%s\n' "$o" | grep -q '^# .*std_test\.craft:[0-9][0-9]*: strings differ at byte 2: got 99, want 100$' || fail_m10 "str line: $o"
printf '%s\n' "$o" | grep -q '^# .*std_test\.craft:[0-9][0-9]*: explicit failure$' || fail_m10 "fail line: $o"
printf '%s\n' "$o" | grep -q '^not ok 2 - fails require$' || fail_m10 "require record: $o"
printf '%s\n' "$o" | grep -q '^# .*std_test\.craft:[0-9][0-9]*: expected 4, got 3$' || fail_m10 "require line: $o"
printf '%s\n' "$o" | grep -q '^# passed 0, failed 2, crashed 0, skipped 0, not run 0$' || fail_m10 "fail summary: $o"

set +e
o=$("$CRAFT" test --no-isolate --filter 'fails multiple' --sci-dir "$STDSCI" \
    --out-dir "$TMP/o_s3" "$TMP/std_test.craft" 2>/dev/null)
rc=$?
set -e
[ "$rc" -eq 1 ] || fail_m10 "no-isolate exit $rc: $o"
printf '%s\n' "$o" | grep -q '^# running: fails multiple$' || fail_m10 "running line: $o"
printf '%s\n' "$o" | grep -q '^not ok 1 - fails multiple$' || fail_m10 "no-isolate record: $o"

set +e
o=$("$CRAFT" test --filter 'timeout case' --test-timeout=100 --sci-dir "$STDSCI" \
    --out-dir "$TMP/o_s4" "$TMP/std_test.craft" 2>/dev/null)
rc=$?
set -e
[ "$rc" -eq 1 ] || fail_m10 "timeout exit $rc: $o"
printf '%s\n' "$o" | grep -q '^not ok 1 - timeout case$' || fail_m10 "timeout record: $o"
printf '%s\n' "$o" | grep -q '^# timeout$' || fail_m10 "timeout line: $o"

set +e
o=$("$CRAFT" test --test-timeout=0 --out-dir "$TMP/o_s5" "$TMP/std_test.craft" 2>"$TMP/o_s5.err")
rc=$?
set -e
[ "$rc" -eq 2 ] || fail_m10 "zero timeout exit $rc: $o $(cat "$TMP/o_s5.err")"

exit 0

