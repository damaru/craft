#!/bin/sh
# Focused checks for gc-backed Dyn handles, IntoDyn/FromDyn dispatch,
# key-view lifetimes, and deep-copy behavior.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
std_case ok_std_dyn_fixes "$F/ok_std_dyn_fixes.craft" --exit 0 || fail=1
std_case trap_std_dyn_cycle "$F/trap_std_dyn_cycle.craft" \
    --trap --err-has "cyclic structure" || fail=1
std_case trap_std_dyn_map_cycle "$F/trap_std_dyn_map_cycle.craft" \
    --trap --err-has "cyclic structure" || fail=1
exit "${fail:-0}"
