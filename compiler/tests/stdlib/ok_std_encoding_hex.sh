#!/bin/sh
# p14: hex encoding/decoding vectors, errors and destination-unchanged checks.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_encoding_hex "$(dirname "$0")/fixtures/ok_std_encoding_hex.craft" --exit 0 --out ""
