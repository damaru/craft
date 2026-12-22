#!/bin/sh
# Native slice n25, revised by ISS-664: a `cinclude` of a header outside the
# C99 table (here POSIX `unistd.h`, found only by the C compiler) is emitted
# as the source wrote it (Q65): the C output `#include`s it, the C compiler
# finds it on its own search path, and the build produces a binary.  The old
# E600-slice refusal in the emitter was ISS-664.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_cinc_posix)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_cinclude_posix: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_cinclude_posix: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/posix.craft" <<'EOF'
use p = cinclude("unistd.h");
fn main() -> i32 { return 0; }
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/posix.craft" \
    -o "$TMP/posix" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi
if grep -q '#include "unistd.h"' "$TMP/build/posix.c" 2>/dev/null; then
    pass "the generated C includes unistd.h as written"
else
    bad "generated C lacks the include: $(grep include "$TMP/build/posix.c" 2>/dev/null | tr '\n' ' ')"
fi
if [ -x "$TMP/posix" ]; then
    pass "binary written"
else
    bad "no binary produced"
fi
rc=0
"$TMP/posix" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "program exits 0"
else
    bad "program exited $rc"
fi

exit "$fail"
