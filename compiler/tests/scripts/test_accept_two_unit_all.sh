#!/bin/sh
# accept-two-unit-all: the g34 acceptance unit uses `embed`, a user
# `cinclude` header from -I, the `std/target` constants, `static_assert` and
# an imported macro, and a second unit imports it.  The conformance fixture
# builds and runs it once; this case checks the other half of Q145: after the
# embedded file changes the interface is stale and the rebuild picks the new
# bytes up.
#
#   1. the fixture builds and runs (payload.txt is 8 bytes: 50 + 8 = 58);
#   2. changing payload.txt makes `--no-rebuild` refuse the interface with
#      the SW_EMBED reason;
#   3. the rebuild succeeds and the program returns 50 + 9 = 59.
#
# A private copy of std/meta.craft and std/target.craft keeps their .sci files in
# this case's scratch directory instead of racing other tests.

set -eu
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
SRC=$SC_ROOT/tests/modules/g_accept_two_unit_all
INC=$SC_ROOT/tests/cinclude/inc
D=$(sc_scratch accept-two-unit)
sc_trap_rm "$D"

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

APP=$D/app
STD=$D/std
mkdir -p "$APP" "$STD"
cp "$SRC/dep.craft" "$SRC/main.craft" "$SRC/payload.txt" "$APP/"
cp "$SC_ROOT/std/meta.craft" "$SC_ROOT/std/target.craft" "$STD/"

# A private build directory: the conformance fixture builds the same unit
# names (main.craft, dep.craft) in the runner's cwd concurrently with this case.
run_ok "$SC" build --emit=legacy --build-dir "$D/build" -I "$STD" -I "$INC" \
    "$APP/main.craft" -o "$APP/prog"
rc=0
"$APP/prog" || rc=$?
[ "$rc" = 58 ] || fail "first build returned $rc, expected 58 (50 + 8)"

# --- the embedded file is a dependency of the macro's unit --------------

printf 'payload!\n' >"$APP/payload.txt"
if _out=$(sc_cmd "$SC_TIMEOUT" "$SC" --no-rebuild check -I "$STD" -I "$INC" \
    "$APP/main.craft" 2>&1); then
    fail "--no-rebuild accepted an interface whose embedded file changed"
fi
printf '%s\n' "$_out" | grep -q 'embedded file changed' ||
    fail "missing the embed staleness reason: $_out"

# --- the rebuild reads the new bytes ------------------------------------

run_ok "$SC" build --emit=legacy --build-dir "$D/build" -I "$STD" -I "$INC" \
    "$APP/main.craft" -o "$APP/prog"
rc=0
"$APP/prog" || rc=$?
[ "$rc" = 59 ] || fail "rebuild returned $rc, expected 59 (50 + 9)"

printf 'accept-two-unit-all: ok\n'
