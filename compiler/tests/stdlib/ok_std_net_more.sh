#!/bin/sh
# Focused std/net runtime coverage: resolve, UDP, from_raw, connect_host, shutdown.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_net_more \
    "$(dirname "$0")/fixtures/ok_std_net_more.craft" --exit 0 --out ""
