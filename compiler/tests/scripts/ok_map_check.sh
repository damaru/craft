#!/bin/sh
# D05 (Requirement 33): spec/examples/map.craft type-checks against the D03/D04
# map stubs, unmodified.
# q: Q99 Q156 Q175 Q97 Q139
set -u
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch map-check)
sc_trap_rm "$TMP"
sc_need_craft
REPO=$(cd "$SC_ROOT/.." && pwd)
mkdir -p "$TMP/sci"

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" --check --sci-dir "$TMP/sci" \
    "$REPO/examples/map/map.craft" \
    >"$TMP/out" 2>"$TMP/err" || rc=$?
if [ "$rc" -ne 0 ] || [ -s "$TMP/err" ]; then
    printf 'ok_map_check: craft --check map.craft exited %s\n' "$rc" >&2
    sed 's/^/  /' "$TMP/out" "$TMP/err" >&2
    exit 1
fi
printf 'ok_map_check: map.craft type-checks against the D03/D04 stubs\n'
