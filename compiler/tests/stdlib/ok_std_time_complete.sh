#!/bin/sh
# Runtime test for the complete std/time API (parse/format, RFC-3339,
# calendar conversions, clocks, errors).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_time_complete \
    "$(dirname "$0")/fixtures/ok_std_time_complete.craft" --exit 0
