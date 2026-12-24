#!/bin/sh
# Focused runtime test for std/io printf width ordering and %i/%p conversions.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_io_printf_order \
    "$(dirname "$0")/fixtures/ok_std_io_printf_order.craft" \
    --exit 0 --out "[   x][x   ] -7"
