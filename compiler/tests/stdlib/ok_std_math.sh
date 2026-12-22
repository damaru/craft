#!/bin/sh
# Runtime test for std/math (CORE-MATH + exact operations + reductions).
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_math "$(dirname "$0")/fixtures/ok_std_math.craft" \
    --exit 0 --out ""
