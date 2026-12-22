#!/bin/sh
# Runtime test for std/net timeouts, handles, and poll readiness.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_net_timeout \
    "$(dirname "$0")/fixtures/ok_std_net_timeout.craft" --exit 0
