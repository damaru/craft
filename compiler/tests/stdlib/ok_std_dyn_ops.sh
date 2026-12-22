#!/bin/sh
# Runtime test for dynamic-file operator/index/call/boxing lowering.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_dyn_ops \
    "$(dirname "$0")/fixtures/ok_std_dyn_ops.craft" --exit 0 --out "dyn=7,1,11,3,ab,42"
