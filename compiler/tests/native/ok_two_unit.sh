#!/bin/sh
# Native slice n3a: a program split over two units.
#
# `main.sc` imports `a.sc` and calls a pub function and reads a pub const from
# it.  The build must emit C for both units, link them into one binary, and
# keep one definition of each item across the link.  It also checks that a
# broken imported unit fails the build instead of producing a binary.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch native_two_unit)
sc_trap_rm "$TMP"
sc_need_safec

fail=0
pass() { printf 'PASS ok_two_unit: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_two_unit: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/a.sc" <<'EOF'
pub fn twice(n: i32) -> i32 { return n * 2; }

pub const BASE: i32 = 10;
EOF

cat >"$TMP/main.sc" <<'EOF'
use a = include("a.sc");
use io = cinclude("stdio.h");

fn main() -> i32 {
    const v: i32 = a.twice(3);
    const sum: i32 = v + a.BASE;
    io.printf("twice(3) = %d\n", v);
    io.printf("BASE = %d\n", a.BASE);
    return sum;
}
EOF

cat >"$TMP/expect.out" <<'EOF'
twice(3) = 6
BASE = 10
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --emit=legacy --build-dir "$TMP/build" --keep-c "$TMP/main.sc" \
    -o "$TMP/prog" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "safec build exits 0"
else
    bad "safec build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -x "$TMP/prog" ]; then
    pass "binary written"
else
    bad "no executable at $TMP/prog"
fi

if [ -s "$TMP/build/a.c" ]; then
    pass "--keep-c leaves the imported unit's C"
else
    bad "no emitted C for a.sc at $TMP/build/a.c"
fi

if [ -s "$TMP/build/main.c" ]; then
    pass "--keep-c leaves the main unit's C"
else
    bad "no emitted C for main.sc at $TMP/build/main.c"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/prog" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 16 ]; then
        pass "program exits 16 (twice(3) + BASE)"
    else
        bad "program exit $rc, wanted 16 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
    if cmp -s "$TMP/run.out" "$TMP/expect.out"; then
        pass "stdout matches exactly"
    else
        bad "stdout differs: $(diff "$TMP/expect.out" "$TMP/run.out" | tr '\n' '|')"
    fi
fi

# Negative: a type error inside the imported unit fails the build and leaves
# no binary.  This exercises the whole unit, not just its interface.
cat >"$TMP/a.sc" <<'EOF'
pub fn twice(n: i32) -> i32 { return n * "two"; }

pub const BASE: i32 = 10;
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --emit=legacy --build-dir "$TMP/bad/build" "$TMP/main.sc" \
    -o "$TMP/bad/prog" >"$TMP/bad.out" 2>"$TMP/bad.err" || rc=$?
if [ "$rc" -eq 1 ]; then
    pass "broken imported unit: build exits 1"
else
    bad "broken imported unit: build exited $rc, wanted 1"
fi
if grep -q 'error:' "$TMP/bad.err"; then
    pass "broken imported unit: a diagnostic is reported"
else
    bad "broken imported unit: no diagnostic: $(tr '\n' ' ' <"$TMP/bad.err")"
fi
if [ ! -e "$TMP/bad/prog" ]; then
    pass "broken imported unit: no binary"
else
    bad "broken imported unit: a binary was produced"
fi

exit "$fail"
