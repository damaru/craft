#!/bin/sh
# Runtime tests for std/arena.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_arena "$(dirname "$0")/fixtures/ok_std_arena.craft" \
    --exit 0 --out ""
std_case ok_std_arena_growth "$(dirname "$0")/fixtures/ok_std_arena_growth.craft" \
    --exit 0 --out ""
std_case ok_std_arena_slice "$(dirname "$0")/fixtures/ok_std_arena_slice.craft" \
    --exit 0 --out ""
std_case ok_std_arena_try "$(dirname "$0")/fixtures/ok_std_arena_try.craft" \
    --exit 0 --out ""
