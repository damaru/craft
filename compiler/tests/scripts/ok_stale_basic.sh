#!/bin/sh
# Basic interface staleness (M2c c36).
#
# Each case compiles a `main.sc` that imports `dep.sc`, so `ensure_current`
# owns the `dep.sci` under test:
#   source change       the changed source hash rebuilds the interface
#   touch-only          an mtime-only change leaves the interface alone
#   deleted interface   a missing `.sci` is rebuilt from source
#   newer version line  `(sci 999)` is rebuilt from source when allowed
#   --no-rebuild        the same stale interface is E404 and is not rewritten
set -u
. "$(dirname "$0")/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch stale)
sc_trap_rm "$TMP"
sc_need_safec
fail=0

bad() {
    printf 'ok_stale_basic: %s\n' "$*" >&2
    fail=1
}

unit() { # unit DIR [VALUE]
    mkdir "$1"
    printf 'pub const A: i32 = %s;\n' "${2:-1}" >"$1/dep.sc"
    printf 'include("dep.sc");\nfn f() -> i32 { return A; }\n' >"$1/main.sc"
}

compile_ok() { # compile_ok DIR: compile DIR/main.sc and require exit 0
    _rc=0
    sc_cmd "$SC_TIMEOUT" "$SAFEC" compile "$1/main.sc" >"$1/out" 2>"$1/err" || _rc=$?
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
grep -q '(init 1)' "$d/dep.sci" || bad "source: initial dep.sci lacks (init 1)"
printf 'pub const A: i32 = 2;\n' >"$d/dep.sc"
compile_ok "$d"
grep -q '(init 2)' "$d/dep.sci" || bad "source: dep.sci not rebuilt from changed source"

# --- touch-only keeps the interface -------------------------------------

d=$TMP/touch
unit "$d" 1
compile_ok "$d"
: >"$d/.stamp"
sleep 1
touch "$d/dep.sc"
compile_ok "$d"
rebuilt=$(find "$d/dep.sci" -newer "$d/.stamp" -print)
[ -z "$rebuilt" ] || bad "touch: dep.sci rebuilt though only its mtime changed"

# --- a deleted interface is rebuilt from source -------------------------

d=$TMP/deleted
unit "$d" 1
compile_ok "$d"
rm -f "$d/dep.sci"
compile_ok "$d"
[ -f "$d/dep.sci" ] || bad "deleted: dep.sci was not recreated"
grep -q '(const pub A' "$d/dep.sci" || bad "deleted: recreated dep.sci lacks the decl"

# --- a newer version line is rebuilt from source ------------------------

d=$TMP/version_rebuild
unit "$d" 1
compile_ok "$d"
bump_version "$d/dep.sci"
printf 'pub const A: i32 = 7;\n' >"$d/dep.sc"
compile_ok "$d"
[ "$(head -n 1 "$d/dep.sci")" = "(sci 3)" ] ||
    bad "version: rebuilt dep.sci still carries the bumped version"
grep -q '(init 7)' "$d/dep.sci" ||
    bad "version: dep.sci was not rebuilt from the current source"

# --- --no-rebuild refuses the stale interface with E404 -----------------

d=$TMP/version_norebuild
unit "$d" 1
compile_ok "$d"
bump_version "$d/dep.sci"
rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" --no-rebuild compile "$d/main.sc" >"$d/out" 2>"$d/err" || rc=$?
[ "$rc" -eq 1 ] || bad "no-rebuild: exit $rc, wanted 1"
grep -q 'E404' "$d/err" || bad "no-rebuild: no E404 diagnostic"
[ "$(head -n 1 "$d/dep.sci")" = "(sci 999)" ] ||
    bad "no-rebuild: the stale dep.sci was overwritten anyway"

exit "$fail"
