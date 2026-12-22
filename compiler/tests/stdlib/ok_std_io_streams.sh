#!/bin/sh
# Runtime test for std/io C stdio streams (stdin read, stdout write/flush, stderr).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_io_streams \
    "$(dirname "$0")/fixtures/ok_std_io_streams.craft" \
    --stdin "hello" --exit 0 --out "OK!" --err "err"
