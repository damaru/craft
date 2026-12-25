#!/bin/sh
# stale-import-form: an import record says whether the path was written
# `include("x")` (quoted: the unit's own directory is searched first) or
# `include(x)` (bare: the -I roots and the std directory only). The two search
# differently, so the staleness rule has to re-check the form that was written.
#
# The record carried no form and the reader defaulted to quoted, so a bare
# import whose name also exists beside the importing unit looked like it had
# moved: a false SW_INCLUDE and an E404 under --no-rebuild.

set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-import-form)

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

INC=$D/inc
APP=$D/app
mkdir -p "$INC" "$APP"
printf 'pub const L: i32 = 1;\n' >"$INC/leaf.craft"
# a same-named file beside the importer: a bare import never looks at it
printf 'pub const L: i32 = 2;\n' >"$APP/leaf.craft"
printf 'include(leaf.craft);\npub const W: i32 = 5;\n' >"$APP/dep.craft"
printf 'include("dep.craft");\nfn f() -> i32 { return W; }\n' >"$APP/main.craft"

run_ok "$SC" compile -I "$INC" "$APP/main.craft"
grep -q '(import "leaf.craft" bare ' "$APP/dep.crafti" ||
    fail "the bare import is not recorded as bare: $(grep import "$APP/dep.crafti")"
run_ok "$SC" -I "$INC" --no-rebuild check "$APP/main.craft"

# A quoted import of a file beside the unit is recorded as quoted, and stays
# current while it resolves through the same root.
printf 'include("leaf.craft");\npub const W: i32 = 5;\n' >"$APP/dep.craft"
run_ok "$SC" -I "$INC" compile "$APP/main.craft"
grep -q '(import "leaf.craft" quoted ' "$APP/dep.crafti" ||
    fail "the quoted import is not recorded as quoted: $(grep import "$APP/dep.crafti")"
run_ok "$SC" -I "$INC" --no-rebuild check "$APP/main.craft"

# The quoted import now resolves through the unit's directory; removing that
# file really is a different resolution (SW_INCLUDE), not a silent rebuild.
rm "$APP/leaf.craft"
if _out=$(sc_cmd "$SC_TIMEOUT" "$SC" -I "$INC" --no-rebuild check "$APP/main.craft" 2>&1); then
    fail "--no-rebuild accepted an interface whose include moved root"
fi
printf '%s\n' "$_out" | grep -q 'include resolves differently' ||
    fail "missing SW_INCLUDE reason: $_out"

printf 'stale-import-form: ok\n'
