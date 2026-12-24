#!/bin/sh
# Runtime test for std/slice: public algorithms, sorting/stability, complexity.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_slice "$(dirname "$0")/fixtures/ok_std_slice.craft" --exit 0 --out ""
