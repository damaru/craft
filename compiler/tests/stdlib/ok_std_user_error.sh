#!/bin/sh
# p14: a user error type implementing error.Error, used both concretely and
# through a `where Error(T)` generic function calling e.message() (ISS-703).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_user_error "$(dirname "$0")/fixtures/ok_std_user_error.craft" \
    --exit 0 --out "" || exit 1
STD_USE_OUT_DIR=1 std_case ok_std_user_error_where "$(dirname "$0")/fixtures/ok_std_user_error_where.craft" \
    --exit 0 --out ""
