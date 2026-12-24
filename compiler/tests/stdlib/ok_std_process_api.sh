#!/bin/sh
# Focused runtime test for std/process: Stdio, pipes, lifecycle, waits,
# concurrent output drain, env/cwd validation, and ExitStatus equality.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_process_api \
    "$(dirname "$0")/fixtures/ok_std_process_api.craft" --exit 0
