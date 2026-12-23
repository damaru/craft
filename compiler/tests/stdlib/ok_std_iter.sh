#!/bin/sh
# End-to-end runtime test for std/iter, for-loop binder destructuring, and
# iterator coverage across std containers and readers.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_iter "$(dirname "$0")/fixtures/ok_std_iter.craft" --exit 0
