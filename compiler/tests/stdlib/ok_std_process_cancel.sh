#!/bin/sh
# Cancellation cleanup for std/process: status/output/wait_output kill and
# reap; wait/wait_timeout leave the child running for kill_and_wait.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_process_cancel \
    "$(dirname "$0")/fixtures/ok_std_process_cancel.craft" --exit 0
