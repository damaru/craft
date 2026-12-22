#!/bin/sh
# End-to-end runtime test for std/poll Poller/PollEvent/Interest/PolErr:
# timeout on an ignored handle, modify/deregister, readiness on stdin, and
# the preserved flat wait surface.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_poll_poller "$(dirname "$0")/fixtures/ok_std_poll_poller.craft" \
    --stdin 'x' --exit 0 --out ""
