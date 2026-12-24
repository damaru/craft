#!/bin/sh
# Focused runtime test for std/io whole-file helpers, read_file return type,
# and error kinds.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_io_files \
    "$(dirname "$0")/fixtures/ok_std_io_files.craft" --exit 0
