# Helpers shared by the tests/scripts/*.sh cases (M2+).
#
#	SCRATCH=$(sc_scratch "name")   fresh temp directory, removed on exit
#	sc_safec                       path to the safec binary under test

set -u

SC_ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SC_SAFEC=${SAFEC:-$SC_ROOT/build/safec}

sc_safec() { printf '%s\n' "$SC_SAFEC"; }

sc_scratch() {
    _d=$(mktemp -d "${TMPDIR:-/tmp}/safec-$1.XXXXXX")
    trap 'rm -rf "$_d"' EXIT HUP INT TERM
    printf '%s\n' "$_d"
}
