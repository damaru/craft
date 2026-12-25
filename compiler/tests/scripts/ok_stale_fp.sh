#!/bin/sh
# stale-fp: an `fp` pragma is part of the configuration hash (it selects the C
# compiler's floating-point flags), and the hash the writer records must be
# the one the staleness rule recomputes.
#
# `pragma_file` records the mode on the unit only while the unit is processed,
# and the staleness check runs first, so the check used to hash the default
# mode: every unit with `pragma(fp(...))` was stale for ever (a rebuild on
# every run, E404 under --no-rebuild).
#
#   1. build the interface, then --no-rebuild accepts it;
#   2. a real configuration change (--ptr-bits) is still SW_CFG;
#   3. changing the pragma is a source change (SW_SRC) and the new mode is
#      recorded in the rebuilt interface.

set -eu
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stale-fp)

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

unit() { # unit MODE
    cat >"$D/dep.craft" <<DEP
pragma(fp($1));
pub fn d(x: f64) -> f64 { return x * 1.5 + x * 0.5; }
DEP
    printf 'include("dep.craft");\nfn f() -> f64 { return d(1.0); }\n' >"$D/main.craft"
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

# --- 1. the pragma's own mode is not a configuration change ------------

unit reassoc
run_ok "$SC" compile "$D/main.craft"
grep -q '"fp-flags" "fp=reassoc' "$D/dep.crafti" ||
    fail "the interface does not record the reassoc flags: $(grep fp-flags "$D/dep.crafti")"
run_ok "$SC" --no-rebuild check "$D/main.craft"

# --- 2. a real configuration change still invalidates it ---------------

expect_no_rebuild 'configuration changed' -- "$SC" --ptr-bits=32 check "$D/main.craft"
run_ok "$SC" check "$D/main.craft"

# --- 3. a pragma change is a source change, and the new mode is kept ----

unit contract
expect_no_rebuild 'source changed' -- "$SC" check "$D/main.craft"
run_ok "$SC" compile "$D/main.craft"
grep -q '"fp-flags" "fp=contract' "$D/dep.crafti" ||
    fail "the rebuilt interface does not record the contract flags"
run_ok "$SC" --no-rebuild check "$D/main.craft"

printf 'stale-fp: ok\n'
