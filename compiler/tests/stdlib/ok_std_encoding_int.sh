#!/bin/sh
# p14: fixed-width LE/BE byte forms, get_*/put_* ranges and byte swaps.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_encoding_int "$(dirname "$0")/fixtures/ok_std_encoding_int.craft" --exit 0 --out ""
