#!/bin/sh
# p14: percent-encoding sets and decoder vectors and errors.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_encoding_percent "$(dirname "$0")/fixtures/ok_std_encoding_percent.craft" --exit 0 --out ""
