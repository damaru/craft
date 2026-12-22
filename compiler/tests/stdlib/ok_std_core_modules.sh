#!/bin/sh
# End-to-end runtime test for std/rand and std/hash modules.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_core_modules "$(dirname "$0")/fixtures/ok_std_core_modules.craft" \
    --exit 0 --out ""
