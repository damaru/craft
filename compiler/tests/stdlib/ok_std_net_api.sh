#!/bin/sh
# Focused coverage for pure std/net address layouts, parse/format, protocols.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_net_api \
    "$(dirname "$0")/fixtures/ok_std_net_api.craft" --exit 0 --out ""
