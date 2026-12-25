#!/bin/sh
# Basic interface staleness (M2c c36).
#
# Each case compiles a `main.craft` that imports `dep.craft`, so `ensure_current`
# owns the `dep.crafti` under test:
#   source change       the changed source hash rebuilds the interface
#   touch-only          an mtime-only change leaves the interface alone
#   deleted interface   a missing `.crafti` is rebuilt from source
#   newer version line  `(sci 999)` is rebuilt from source when allowed
#   --no-rebuild        the same stale interface is E404 and is not rewritten
set -u
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch stale)
sc_trap_rm "$TMP"
sc_need_craft
fail=0

bad() {
    printf 'ok_stale_basic: %s\n' "$*" >&2
    fail=1
}

unit() { # unit DIR [VALUE]
    mkdir "$1"
    printf 'pub const A: i32 = %s;\n' "${2:-1}" >"$1/dep.craft"
    printf 'include("dep.craft");\nfn f() -> i32 { return A; }\n' >"$1/main.craft"
}

compile_ok() { # compile_ok DIR: compile DIR/main.craft and require exit 0
    _rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" compile "$1/main.craft" >"$1/out" 2>"$1/err" || _rc=$?
    if [ "$_rc" -ne 0 ]; then
        bad "$1: compile exited $_rc"
        sed 's/^/  /' "$1/err" >&2
    fi
    return "$_rc"
}

bump_version() { # bump_version FILE: replace the first line with (sci 999)
    sed '1s/.*/(sci 999)/' "$1" >"$1.n"
    mv "$1.n" "$1"
}

# --- source change rebuilds from the new source -------------------------

d=$TMP/source
unit "$d" 1
compile_ok "$d"
grep -q '(init 1)' "$d/dep.crafti" || bad "source: initial dep.crafti lacks (init 1)"
printf 'pub const A: i32 = 2;\n' >"$d/dep.craft"
compile_ok "$d"
grep -q '(init 2)' "$d/dep.crafti" || bad "source: dep.crafti not rebuilt from changed source"

# --- touch-only keeps the interface -------------------------------------

d=$TMP/touch
unit "$d" 1
compile_ok "$d"
: >"$d/.stamp"
sleep 1
touch "$d/dep.craft"
compile_ok "$d"
rebuilt=$(find "$d/dep.crafti" -newer "$d/.stamp" -print)
[ -z "$rebuilt" ] || bad "touch: dep.crafti rebuilt though only its mtime changed"

# --- a deleted interface is rebuilt from source -------------------------

d=$TMP/deleted
unit "$d" 1
compile_ok "$d"
rm -f "$d/dep.crafti"
compile_ok "$d"
[ -f "$d/dep.crafti" ] || bad "deleted: dep.crafti was not recreated"
grep -q '(const pub A' "$d/dep.crafti" || bad "deleted: recreated dep.crafti lacks the decl"

# --- a newer version line is rebuilt from source ------------------------

d=$TMP/version_rebuild
unit "$d" 1
compile_ok "$d"
bump_version "$d/dep.crafti"
printf 'pub const A: i32 = 7;\n' >"$d/dep.craft"
compile_ok "$d"
[ "$(head -n 1 "$d/dep.crafti")" = "(sci 3)" ] ||
    bad "version: rebuilt dep.crafti still carries the bumped version"
grep -q '(init 7)' "$d/dep.crafti" ||
    bad "version: dep.crafti was not rebuilt from the current source"

# --- --no-rebuild refuses the stale interface with E404 -----------------

d=$TMP/version_norebuild
unit "$d" 1
compile_ok "$d"
bump_version "$d/dep.crafti"
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" --no-rebuild compile "$d/main.craft" >"$d/out" 2>"$d/err" || rc=$?
[ "$rc" -eq 1 ] || bad "no-rebuild: exit $rc, wanted 1"
grep -q 'E404' "$d/err" || bad "no-rebuild: no E404 diagnostic"
[ "$(head -n 1 "$d/dep.crafti")" = "(sci 999)" ] ||
    bad "no-rebuild: the stale dep.crafti was overwritten anyway"

exit "$fail"
