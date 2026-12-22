#!/bin/sh
# Runtime test for std/arena.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_arena "$(dirname "$0")/fixtures/ok_std_arena.craft" \
    --exit 0 --out ""
