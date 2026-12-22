#!/bin/sh
# Runtime test for the P2 std/math surface (out-dir build, exact stdout).
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_math_p2.craft"
SCRATCH=$(sc_scratch ok_std_math_p2)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_math_p2: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_math_p2: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want='bits=3ff0000000000000 8000000000000000 3f800000 1 1
class=2 4 1 3 0
pred=1 0 0 1 0 1
predf=1 1 1
sign=1 1 1 1 1
clamp=1 1 1
round=1 1 1 1 1
modf=1 1 1 1
scale=1 3 1 1 1
pow=1 1 1 1 1 1
trig=1 1 1 1 1
trigf=1 1 1 1
red=1 1 1 1 1
gen=3 7 10 0
const=1 1 1 1'
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_math_p2: stdout mismatch\n--- got ---\n%s\n--- want ---\n%s\n' "$got" "$want" >&2
    exit 1
fi
printf 'PASS ok_std_math_p2\n'
