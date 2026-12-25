#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_nested_vec "$(dirname "$0")/fixtures/ok_std_nested_vec.craft" --exit 0 --out "val= 1.000000  speedup= 5.000000"
