#!/bin/sh
# stale-search: a search-path change makes an interface stale (SW_INCLUDE)
# and the rebuild follows the new file.
#
#   1. a quoted include moves from the unit directory (root "file") to a
#      later -I directory (root "include");
#   2. a bare include in the toolchain std directory (root "std") is
#      shadowed by a local -I copy (root "include").
#
# The stale reason is observed through --no-rebuild, then the plain run
# rebuilds the unit against the newly selected file.

set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-search)

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

expect_no_rebuild() { # expect_no_rebuild PATTERN -- ARGS...
    _pat=$1
    shift 2
    if _out=$(sc_cmd "$SC_TIMEOUT" "$@" --no-rebuild 2>&1); then
        fail "--no-rebuild accepted a stale interface"
    fi
    printf '%s\n' "$_out" | grep -q "$_pat" ||
        fail "stale reason missing '$_pat': $_out"
}

# --- 1. quoted include: file -> include ---------------------------------

A=$D/a
B=$D/b
APP=$D/app
mkdir -p "$A" "$B" "$APP"

printf 'include(dep.craft);\nfn main() -> i32 { return W; }\n' >"$APP/main.craft"
printf 'include("leaf.craft");\npub const W: i32 = leafV;\n' >"$A/dep.craft"
printf 'pub const leafV: i32 = 7;\n' >"$A/leaf.craft"

run_ok "$SC" compile -I "$A" "$APP/main.craft"
grep -q '(root file)' "$A/dep.crafti" || fail "first run did not resolve leaf in the unit directory"

mv "$A/leaf.craft" "$B/leaf.craft"
printf 'pub const leafV: i32 = 9;\n' >"$B/leaf.craft"

expect_no_rebuild 'include resolves differently' -- "$SC" compile -I "$B" -I "$A" "$APP/main.craft"
grep -q '(root file)' "$A/dep.crafti" || fail "the stale interface changed before a rebuild"

run_ok "$SC" compile -I "$B" -I "$A" "$APP/main.craft"
grep -q '(root include)' "$A/dep.crafti" || fail "rebuilt interface still records the old root"
[ -f "$B/leaf.crafti" ] || fail "rebuilt unit did not write an interface beside the new file"
grep -q '(init 9)' "$B/leaf.crafti" || fail "rebuild used the old leaf source"

# --- 2. bare include: std -> shadowing -I -------------------------------

SD=$D/std
LD=$D/local
APP2=$D/app2
mkdir -p "$SD" "$LD" "$APP2"

printf 'include(dep.craft);\nfn main() -> i32 { return W; }\n' >"$APP2/main.craft"
printf 'include(leaf.craft);\npub const W: i32 = leafV;\n' >"$SD/dep.craft"
printf 'pub const leafV: i32 = 1;\n' >"$SD/leaf.craft"
printf 'pub const leafV: i32 = 2;\n' >"$LD/leaf.craft"

run_ok "$SC" compile --std-dir "$SD" "$APP2/main.craft"
grep -q '(root std)' "$SD/dep.crafti" || fail "first run did not resolve leaf in the std directory"

expect_no_rebuild 'include resolves differently' -- \
    "$SC" compile --std-dir "$SD" -I "$LD" "$APP2/main.craft"
grep -q '(root std)' "$SD/dep.crafti" || fail "the stale interface changed before a rebuild"

run_ok "$SC" compile --std-dir "$SD" -I "$LD" "$APP2/main.craft"
grep -q '(root include)' "$SD/dep.crafti" || fail "rebuilt interface does not record the shadowing root"
[ -f "$LD/leaf.crafti" ] || fail "rebuilt unit did not write an interface beside the shadowing file"
grep -q '(init 2)' "$LD/leaf.crafti" || fail "rebuild used the std copy instead of the shadowing file"

printf 'stale-search: ok\n'
