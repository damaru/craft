#!/bin/sh
# Runtime and target-capability test for std/setjmp.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_setjmp.craft"
std_case ok_std_setjmp "$FIX" --exit 0 || exit 1
SCRATCH=$(sc_scratch ok_std_setjmp_cap)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" check --target-key c-setjmp=0 --check-target "$FIX" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'FAIL ok_std_setjmp: c-setjmp=0 check unexpectedly succeeded\n' >&2
    exit 1
fi
printf '%s\n' "$out" | grep -q 'E214' || {
    printf 'FAIL ok_std_setjmp: missing E214 for c-setjmp=0:\n%s\n' "$out" >&2
    exit 1
}
printf 'PASS ok_std_setjmp_cap\n'
