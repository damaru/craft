#!/bin/sh
# Runtime test for the P2 std/dyn surface (out-dir build, exact stdout).
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_dyn.craft"
SCRATCH=$(sc_scratch ok_std_dyn)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_dyn: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_dyn: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want='tags=0 1 2 3 4 5 6
vals=1 41 2.50 2 1 41
try=0 0 1 1 1
fd_i=41 fd_o=2:u64 fd_b=1
fd_f=1
list len=1 at1=15 pop=20 rem=9 has=0
map len=1 hasa=1 geta=9 keys=1 rem=2
fn tag=7 call=42
ops=3 12 5 3 -5 1 1 1
iter=15 cnt=1 mapkeys=1 copy=1 strcnt=3
compat=7 1 8
host=8 123
closure=101'
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_dyn: stdout mismatch\n--- got ---\n%s\n--- want ---\n%s\n' "$got" "$want" >&2
    exit 1
fi
printf 'PASS ok_std_dyn\n'
