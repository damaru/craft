#!/bin/sh
# Focused runtime coverage for std/vec methods, protocols, raw parts, Writer.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_api \
    "$(dirname "$0")/fixtures/ok_std_vec_api.craft" --exit 0 --out ""
