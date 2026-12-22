#!/bin/sh
# Runtime test for std/poll (timeout and readiness paths).
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_poll "$(dirname "$0")/fixtures/ok_std_poll.craft" \
    --stdin x --exit 0 --out ""
