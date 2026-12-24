#!/bin/sh
# Focused runtime test for std/io buffering, Lines validation, and error paths.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_io_buf \
    "$(dirname "$0")/fixtures/ok_std_io_buf.craft" --exit 0
