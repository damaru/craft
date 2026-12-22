#!/bin/sh
# Runtime test for std/mem.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_mem "$(dirname "$0")/fixtures/ok_std_mem.craft" \
    --exit 0 --out ""
