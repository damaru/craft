#!/bin/sh
# Native slice n25: a cinclude outside the derived header set fails loudly.
#
# `unistd.h` carries no `// header:` entry in prelude/c99.sc, so it is not in
# the supported set.  Both `safec check --dump-safec-c` (which prints the
# lowerer's own message) and `safec build` must exit 1, and build must not
# produce a binary.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch native_cinc_unsup)
sc_trap_rm "$TMP"
sc_need_safec

fail=0
pass() { printf 'PASS err_cinclude_unsupported: %s\n' "$1"; }
bad() {
    printf 'FAIL err_cinclude_unsupported: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/unsup.sc" <<'EOF'
use bad = cinclude("unistd.h");
fn main() -> i32 { return 0; }
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" check --dump-safec-c "$TMP/unsup.sc" \
    >"$TMP/check.out" 2>"$TMP/check.err" || rc=$?
if [ "$rc" -eq 1 ]; then
    pass "safec check exits 1"
else
    bad "safec check exited $rc, wanted 1"
fi
if grep -q "cinclude of 'unistd.h' is not supported yet" "$TMP/check.err"; then
    pass "check names the unsupported header"
else
    bad "check stderr did not name unistd.h: $(tr '\n' ' ' <"$TMP/check.err")"
fi

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" build --build-dir "$TMP/build" "$TMP/unsup.sc" -o "$TMP/unsup" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 1 ]; then
    pass "safec build exits 1"
else
    bad "safec build exited $rc, wanted 1"
fi
if grep -q 'E600-slice' "$TMP/build.err"; then
    pass "build stderr names E600-slice"
else
    bad "no E600-slice on build stderr: $(tr '\n' ' ' <"$TMP/build.err")"
fi
if [ ! -e "$TMP/unsup" ]; then
    pass "no binary produced"
else
    bad "a binary was produced for an unsupported header"
fi

exit "$fail"
