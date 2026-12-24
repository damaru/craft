#!/bin/sh
# Runtime coverage for std/convert: From, TryFrom, ErrFrom-over-From
# precedence at `?`, and the From fallback including a cross-unit impl.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_convert "$F/ok_std_convert.craft" \
    --exit 0 --out "" || fail=1
std_case ok_std_convert_visibility "$F/ok_std_convert_visibility.craft" \
    --exit 0 --out "" || fail=1
exit "$fail"
