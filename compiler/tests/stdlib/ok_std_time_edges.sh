#!/bin/sh
# Focused edge tests for std/time: from_secs_f64 range/rounding, exact
# checked_div/checked_mul, negative-year RFC-3339 round trip, error kinds,
# calendar boundaries, compatibility aliases and SystemTime arithmetic.
set -u
. "$(dirname "$0")/lib.sh"
HERE=$(cd "$(dirname "$0")" && pwd)
STD_USE_OUT_DIR=1 std_case ok_std_time_edges "$HERE/fixtures/ok_std_time_edges.craft" \
    --exit 0 || exit 1
STD_USE_OUT_DIR=1 std_case trap_time_write_invalid_dt \
    "$HERE/fixtures/trap_time_write_invalid_dt.craft" --trap || exit 1
STD_USE_OUT_DIR=1 std_case trap_time_write_system_oor \
    "$HERE/fixtures/trap_time_write_system_oor.craft" --trap
