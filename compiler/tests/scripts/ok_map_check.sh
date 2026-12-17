#!/bin/sh
# D05 (Requirement 33): spec/examples/map.sc type-checks against the D03/D04
# map stubs, unmodified.
# q: Q99 Q156 Q175 Q97 Q139
set -u
. "$(dirname "$0")/lib.sh"

SAFEC=$(sc_safec)
TMP=$(sc_scratch map-check)
sc_trap_rm "$TMP"
sc_need_safec
REPO=$(cd "$SC_ROOT/.." && pwd)
mkdir -p "$TMP/sci"

rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" --check --sci-dir "$TMP/sci" \
    -I "$SC_ROOT/tests/generics/map_stubs" "$REPO/spec/examples/map.sc" \
    >"$TMP/out" 2>"$TMP/err" || rc=$?
if [ "$rc" -ne 0 ] || [ -s "$TMP/err" ]; then
    printf 'ok_map_check: safec --check map.sc exited %s\n' "$rc" >&2
    sed 's/^/  /' "$TMP/out" "$TMP/err" >&2
    exit 1
fi
printf 'ok_map_check: map.sc type-checks against the D03/D04 stubs\n'
