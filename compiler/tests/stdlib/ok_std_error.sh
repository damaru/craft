#!/bin/sh
# p14: errno set/get and Errno.message for 0, EDOM, ERANGE, EILSEQ and an
# unknown code, plus the Error(Errno) and Error(Cancelled) bindings of
# std/error (p11).
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_error "$(dirname "$0")/fixtures/ok_std_error.craft" --exit 0 --out ""
