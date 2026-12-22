#!/bin/sh
# Native slice: the specification's own `print` macro, end to end.
#
# spec/examples/print.craft is the example a new reader tries first: a `comptime fn`
# that returns `stmt`, a quote, a spliced caller expression, an `unsafe` block
# inside the quote and a foreign `print_i32` the host provides.  It exercises
# statement-position expansion and the partial-C reporting path, so it is worth
# pinning: this fixture builds it with the host stub linked in and checks the
# exact bytes it prints.
#
# It also proves --ld-flag reaches the link: without it `print_i32` is
# undefined and the build cannot succeed at all.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
TMP=$(sc_scratch native_spec_print)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_spec_print: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_spec_print: %s\n' "$1" >&2
    fail=1
}

# The host half of the example: the C function the Craft file declares.
cat >"$TMP/host.c" <<'EOF'
#include <stdint.h>
#include <stdio.h>

void print_i32(int32_t x) { printf("%d\n", (int)x); }
EOF

cat >"$TMP/expect" <<'EOF'
42
7
84
EOF

cat >"$TMP/print.craft" <<'EOF'
extern "C" {
    fn print_i32(x: i32);
}

comptime fn print(x: token) -> stmt {
    return quote {
        unsafe { print_i32($x); }
    };
}

fn main() -> i32 {
    const a: i32 = 42;
    print(a);
    print(7);
    print(a * 2);
    return 0;
}
EOF

cc -std=c11 -c "$TMP/host.c" -o "$TMP/host.o"

# Without --ld-flag the foreign function is undefined: the build must fail and
# must say so, rather than producing a binary that cannot link.
if "$CRAFT" build --emit=legacy --build-dir "$TMP/need" \
    "$TMP/print.craft" -o "$TMP/need/print" 2>"$TMP/err" >/dev/null; then
    bad "build without --ld-flag should fail (print_i32 is undefined)"
else
    pass "build without --ld-flag fails"
fi

if "$CRAFT" build --emit=legacy --build-dir "$TMP/b" \
    --ld-flag "$TMP/host.o" "$TMP/print.craft" -o "$TMP/print" \
    >"$TMP/out" 2>"$TMP/builderr"; then
    pass "build exits 0"
else
    bad "build exits 0 (see $TMP/builderr)"
fi

if [ -x "$TMP/print" ]; then
    pass "binary written"
else
    bad "binary written"
fi

if [ -x "$TMP/print" ] && "$TMP/print" >"$TMP/stdout" 2>&1; then
    if cmp -s "$TMP/stdout" "$TMP/expect"; then
        pass "stdout matches exactly"
    else
        bad "stdout matches exactly (got: $(tr '\n' ' ' <"$TMP/stdout"))"
    fi
else
    bad "program runs"
fi

if [ "$fail" -ne 0 ]; then
    exit 1
fi
