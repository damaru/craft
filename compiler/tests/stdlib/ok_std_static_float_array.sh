#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_static_float_array "$(dirname "$0")/fixtures/ok_std_static_float_array.craft" --exit 0
