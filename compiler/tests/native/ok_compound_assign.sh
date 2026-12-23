#!/bin/sh
# Native slice: a compound assignment lowers to the checked operation (LE-C3).
#
# `x += y` used to be printed with the C compound operator, so no chelp_* path
# was taken: `x += 1` at i32::MAX reached C's signed overflow (undefined, and
# `-O2` may assume it never happens), `x /= -1` a raw signed division that is
# undefined at MIN, and `x <<= 40` a raw out-of-range shift.  The binary
# spelling `x = x + y` was checked all along.  Each operator now goes through
# the same helper the binary spelling uses, and the place is taken by address,
# so it is still evaluated exactly once (Q81: "the place p and its keys are
# evaluated once, then e, then the read-modify-write") -- the emitted C is
# checked for that, because a place with a side effect in it cannot be written
# yet (a call in an index is E600-slice for a plain `=` too).
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_compound_assign)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_compound_assign: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_compound_assign: %s\n' "$1" >&2
    fail=1
}

# The wrapped values are the ones the language defines (integer arithmetic
# wraps modulo 2^n, §4.1); the C must not be left with a signed overflow to
# reach them, which is what the helper call in the emitted C proves.
cat >"$TMP/wrap.craft" <<'EOF'
use io = cinclude("stdio.h");

fn main() -> i32 {
    var x: i32 = 2147483647;
    x += 1;
    var a: [4]i32 = [1, 2, 3, 4];
    var k: i32 = 2;
    a[k] += 10;
    var m: i32 = 17;
    m /= 5;
    var sh: i32 = 3;
    sh <<= 4;
    var i: i32 = 0;
    var s: i32 = 0;
    while i < 3 {
        s += i;
        i += 1;
    }
    io.printf("%d %d %d %d %d %d\n", x, a[2], m, sh, s, i);
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/wrap.craft" -o "$TMP/wrap" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "compound assignments build"
else
    bad "build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/wrap" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    got=$(tr '\n' ' ' <"$TMP/run.out")
    if [ "$rc" -eq 0 ] && [ "$got" = "-2147483648 13 3 48 3 3 " ]; then
        pass "wrapping add, indexed add, division, shift and a loop step"
    else
        bad "exit $rc, stdout '$got', wanted '-2147483648 13 3 48 3 3 '"
    fi

    C=$TMP/build/wrap.c
    if [ -f "$C" ] && grep -q 'sc_H6addasg' "$C"; then
        pass "the emitted C calls the checked add helper"
    else
        bad "no sc_H6addasg helper call in the emitted C"
    fi
    if [ -f "$C" ] && ! grep -Eq 'l_x \+=|l_m /=|l_sh <<=|l_s \+=' "$C"; then
        pass "no raw compound operator is left in the emitted C"
    else
        bad "the emitted C still prints a raw compound operator"
    fi
    n=0
    if [ -f "$C" ]; then
        n=$(grep -c '&(l_x)' "$C" || true)
    fi
    if [ "$n" -eq 1 ]; then
        pass "the place is taken by address exactly once"
    else
        bad "the place appears by address $n time(s), wanted 1"
    fi
fi

# The two operators that are undefined at a boundary in C must trap, exactly
# as their binary spellings do: MIN / -1 and a shift count >= the width.
cat >"$TMP/div.craft" <<'EOF'
fn main() -> i32 {
    var x: i32 = -2147483648;
    var y: i32 = -1;
    x /= y;
    return x;
}
EOF
cat >"$TMP/shift.craft" <<'EOF'
fn main() -> i32 {
    var x: i32 = 1;
    var n: i32 = 40;
    x <<= n;
    return x;
}
EOF

for t in div shift; do
    rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build-$t" \
        "$TMP/$t.craft" -o "$TMP/$t" >"$TMP/$t.out" 2>"$TMP/$t.err" || rc=$?
    if [ "$rc" -ne 0 ]; then
        bad "$t.craft did not build: $(tr '\n' ' ' <"$TMP/$t.err")"
        continue
    fi
    rc=0
    sc_cmd 30 "$TMP/$t" >"$TMP/$t.run.out" 2>"$TMP/$t.run.err" || rc=$?
    if [ "$rc" -ne 0 ] && grep -q 'craft trap' "$TMP/$t.run.err"; then
        pass "$t trap fires"
    else
        bad "$t exit $rc, stderr '$(tr '\n' ' ' <"$TMP/$t.run.err")', wanted a trap"
    fi
done

exit "$fail"
