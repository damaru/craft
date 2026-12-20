#!/bin/sh
# Runtime smoke test for std/target constants.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_target "$(dirname "$0")/fixtures/ok_std_target.sc" \
    --exit 0 --out ""
