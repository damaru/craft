#!/bin/sh
# Native slice n07: a type error stops `craft build`.
#
# A program that returns a `str` from an `i32` function is rejected by the
# typer before emission: build exits 1, an error diagnostic is printed, no
# binary is linked and no C translation unit is left behind.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_tycheck)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS err_typecheck: %s\n' "$1"; }
bad() {
    printf 'FAIL err_typecheck: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/bad.craft" <<'EOF'
fn main() -> i32 { return "not an int"; }
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build" "$TMP/bad.craft" -o "$TMP/bad" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -eq 1 ]; then
    pass "craft build exits 1"
else
    bad "craft build exited $rc, wanted 1"
fi

if grep -q 'error: E[0-9]' "$TMP/build.err"; then
    pass "stderr carries an error diagnostic"
else
    bad "no error diagnostic on stderr: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ ! -e "$TMP/bad" ]; then
    pass "no binary produced"
else
    bad "a binary was produced despite the type error"
fi

if ! ls "$TMP/build"/*.c >/dev/null 2>&1; then
    pass "no C translation unit left behind"
else
    bad "generated C left in the build dir"
fi

exit "$fail"
