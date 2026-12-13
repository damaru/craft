#!/bin/sh
# stale-cinclude: what a `cinclude` record says about the header must be
# something the staleness rule can actually re-check.
#
# The record used to claim root "file" and an empty sha for every header, so
# `cincs_stale` looked for the header in the unit's directory and compared it
# against "": every unit with a `cinclude` was stale for ever (a rebuild on
# every run, E404 under --no-rebuild).
#
#   1. a system header (`stdio.h`, which only the C compiler resolves) is
#      recorded as root `cc` and accepted by --no-rebuild;
#   2. a header this compiler can see (a whitelisted name that is also in the
#      unit's directory) is recorded with its root and content hash, and a
#      changed header is SW_CINC.

set -eu
. "$(dirname "$0")/lib.sh"

SC=$(sc_safec)
sc_need_safec
D=$(sc_scratch stale-cinclude)

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

run_ok() {
    sc_cmd "$SC_TIMEOUT" "$@" || fail "command failed: $*"
}

# --- 1. a system header ------------------------------------------------

SYS=$D/sys
mkdir -p "$SYS"
cat >"$SYS/dep.sc" <<'DEP'
cinclude("stdio.h");
pub fn g() -> i32 { return 1; }
DEP
printf 'include("dep.sc");\nfn f() -> i32 { return g(); }\n' >"$SYS/main.sc"

run_ok "$SC" compile "$SYS/main.sc"
grep -q '(cinclude "stdio.h" quoted (found (root cc) (rel "stdio.h"))' "$SYS/dep.sci" ||
    fail "the system header is not recorded as a cc root: $(grep cinclude "$SYS/dep.sci")"
run_ok "$SC" --no-rebuild check "$SYS/main.sc"

# --- 2. a header in the unit's own directory ---------------------------

LOC=$D/local
mkdir -p "$LOC"
printf 'int declared_here(int);\n' >"$LOC/stdio.h"
cat >"$LOC/dep.sc" <<'DEP'
cinclude("stdio.h");
pub fn g() -> i32 { return 1; }
DEP
printf 'include("dep.sc");\nfn f() -> i32 { return g(); }\n' >"$LOC/main.sc"

run_ok "$SC" compile "$LOC/main.sc"
grep -q '(cinclude "stdio.h" quoted (found (root file) (rel "stdio.h")) (sha "[0-9a-f]' \
    "$LOC/dep.sci" || fail "the visible header has no content hash: $(grep cinclude "$LOC/dep.sci")"
run_ok "$SC" --no-rebuild check "$LOC/main.sc"

printf 'int declared_here(int, int);\n' >"$LOC/stdio.h"
if _out=$(sc_cmd "$SC_TIMEOUT" "$SC" --no-rebuild check "$LOC/main.sc" 2>&1); then
    fail "--no-rebuild accepted an interface whose C header changed"
fi
printf '%s\n' "$_out" | grep -q 'cinclude resolves differently' ||
    fail "missing SW_CINC reason: $_out"
run_ok "$SC" check "$LOC/main.sc"
run_ok "$SC" --no-rebuild check "$LOC/main.sc"

printf 'stale-cinclude: ok\n'
