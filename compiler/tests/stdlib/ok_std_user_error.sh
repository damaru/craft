#!/bin/sh
# p14: a user error type satisfying error.Error, used through a `where
# Error(T)` function calling e.message().
#
# The concrete fixture is built and run end to end.  The `where Error(T)`
# fixture is checked (its satisfaction and e.message() must type-check); its
# build needs generic function lowering (ISS-701) and is deferred, so the
# script does not claim it ran.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_user_error "$(dirname "$0")/fixtures/ok_std_user_error.sc" \
    --exit 0 --out ""

SAFEC=$(sc_safec)
if [ ! -x "$SAFEC" ]; then
    printf 'FAIL ok_std_user_error_where: no safec binary\n' >&2
    exit 1
fi
tmp=$(sc_scratch "stdlib-user-error-where") || exit 1
rc=0
sc_cmd "$SC_TIMEOUT" "$SAFEC" check --sci-dir "$tmp/sci" \
    "$(dirname "$0")/fixtures/ok_std_user_error_where.sc" \
    >"$tmp/check.out" 2>"$tmp/check.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'PASS ok_std_user_error_where_check\n'
else
    printf 'FAIL ok_std_user_error_where_check: safec check exited %s: %s\n' \
        "$rc" "$(tr '\n' ' ' <"$tmp/check.err")" >&2
fi
rm -rf "$tmp"
exit "$rc"
