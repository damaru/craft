#!/bin/sh
# Runtime test for Vec/VecIntoIter element drop loops (reverse order, clear, truncate).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_drop \
    "$(dirname "$0")/fixtures/ok_std_vec_drop.craft" --exit 0 \
    --out "$(printf 'd3\nd2\nd1\nd20\nd10\nd300\nd200\nd100\nd5\nd4')"
