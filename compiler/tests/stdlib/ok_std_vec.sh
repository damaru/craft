#!/bin/sh
# End-to-end runtime test for std/vec: new/push/get/set/pop/len/iter with
# varied values.  Uses out-dir mode (the mode the stdlib lowering supports
# fully for imported generic method calls).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec "$(dirname "$0")/fixtures/ok_std_vec.craft" \
    --exit 0 --out "$(printf 'len0=0\nlen3=3\nget=10,20,30\nidx=10,20,30\nsetidx=25 ref=25\nset=99\npop=30\npop=99\npop=10\nempty=1\nlen0b=0\nlen10=10 first=0 last=27\niter sum=135 count=10\nconsume sum=10\nconsume break=7')"
