#!/bin/sh
# Global logger state machine, comptime front-ends and atexit flush for std/log.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_log_global "$(dirname "$0")/fixtures/ok_std_log_global.craft" \
    --exit 0 \
    --out 'cap-flush
log global ok
cap-flush' \
    --err-has 'default-err at=' \
    --err-has 'ok_std_log_global.craft:'
