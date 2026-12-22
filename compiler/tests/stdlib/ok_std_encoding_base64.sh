#!/bin/sh
# p14: RFC 4648 Base64 vectors, padding and canonical-bit error rules.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_encoding_base64 "$(dirname "$0")/fixtures/ok_std_encoding_base64.craft" --exit 0 --out ""
