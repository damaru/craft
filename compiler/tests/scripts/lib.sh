# Helpers shared by the script-mode cases (tests/scripts, tests/native).
#
#	SCRATCH=$(sc_scratch "name")   fresh temp directory
#	sc_trap_rm "$SCRATCH"          remove it on exit and on signals
#	sc_safec                       path to the safec binary under test
#	sc_need_safec                  exit 2 now if that binary is missing
#	sc_cmd SECS CMD...             run CMD under timeout(1), rc 124 on hang
#
# `sc_scratch` cannot install the cleanup trap itself: it runs inside the
# command-substitution subshell, whose exit would delete the directory before
# the caller ever used it.  The caller owns the trap (`sc_trap_rm`).

set -u

SC_ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SC_SAFEC=${SAFEC:-$SC_ROOT/build/safec}

sc_safec() { printf '%s\n' "$SC_SAFEC"; }

sc_scratch() {
    mktemp -d "${TMPDIR:-/tmp}/safec-$1.XXXXXX" || exit 2
}

sc_trap_rm() {
    _sc_rm=$1
    trap 'rm -rf "$_sc_rm"' EXIT HUP INT TERM
}

# A hung compiler or C compiler must fail the case, not the suite.  The
# runner also wraps each script, but that budget is coarse (the whole
# script); this one bounds a single command so the failure names it.
SC_TIMEOUT=${SC_TIMEOUT:-60}

sc_need_safec() {
    if [ ! -x "$SC_SAFEC" ]; then
        printf 'FAIL: no safec binary at %s (run: make -C compiler)\n' \
            "$SC_SAFEC" >&2
        exit 2
    fi
}

sc_cmd() { # sc_cmd SECS CMD...
    _sc_t=$1
    shift
    if command -v timeout >/dev/null 2>&1; then
        timeout "$_sc_t" "$@"
    else
        "$@"
    fi
}
