#!/bin/sh
# Runtime smoke test for std/proof descriptors.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_proof "$(dirname "$0")/fixtures/ok_std_proof.craft" \
    --exit 0 --out ""
