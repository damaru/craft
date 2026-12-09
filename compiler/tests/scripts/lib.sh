# Helpers shared by the tests/scripts/*.sh cases (M2+).
#
#	SCRATCH=$(sc_scratch "name")   fresh temp directory
#	sc_trap_rm "$SCRATCH"          remove it on exit and on signals
#	sc_safec                       path to the safec binary under test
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
