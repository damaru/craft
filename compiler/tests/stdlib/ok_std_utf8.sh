#!/bin/sh
# Runtime test for std/utf8 (out-dir build, exact stdout).
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_utf8.craft"
SCRATCH=$(sc_scratch ok_std_utf8)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_utf8: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_utf8: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want='valid=1 1 1 1
count=3 3 2 0
len_utf8=1 2 3 4
enc=1:650 2:195169 4:240159152128
into=2 195 169
bound=0 1 0
dec=68 1
decempty=0 0
iter=2 sum=1f641 rest=0
badcount=2 1 2 2
max1=fffd
max2=41
maxrest=0
ov=2 0
sur=5 0
oor=6 0
tr=3 0
inv=2 1
ok=4'
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_utf8: stdout mismatch\n--- got ---\n%s\n--- want ---\n%s\n' "$got" "$want" >&2
    exit 1
fi
printf 'PASS ok_std_utf8\n'
