#!/bin/sh
# Runtime test for errobj.with_context as a ? context wrapper.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_with_context "$(dirname "$0")/fixtures/ok_std_with_context.craft" --exit 0 --out ""
