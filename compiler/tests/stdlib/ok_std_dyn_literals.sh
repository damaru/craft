#!/bin/sh
# Runtime test for dynamic-file list/map literals lowering to Dyn values.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_dyn_literals \
    "$(dirname "$0")/fixtures/ok_std_dyn_literals.craft" --exit 0 --out ""
