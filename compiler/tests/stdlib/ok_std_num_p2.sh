#!/bin/sh
# Runtime test for the P2 std/num surface (out-dir build, exact stdout).
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_num_p2.craft"
SCRATCH=$(sc_scratch ok_std_num_p2)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_num_p2: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_num_p2: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want='i32=42 i64min=-9223372036854775808 u64max=18446744073709551615
plus=8 u32=4294967295 i64=2147483648 i32max=2147483647
e1=0:0 e2=0:1 e3=1:2 e4=2:9 e5=3:10 e6=1:0 i8=-128
r16=255 r2=10 r36=1295 r8=511
i8r=-128 badr=1:0 negr=1:0
t1=127 t2=-128 t3=none t4=0 t5=0 t6=none t7=none t8=none
sat=127 -128 0 255 0 9223372036854775807 0 0
f1=1 f2=1 f3=1 f4=1 f5=1 f6=1 f32a=1 f32b=1
fe1=0:0 fe2=1:2 fe3=1:1 fe4=1:0 fe5=1:3'
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_num_p2: stdout mismatch\n--- got ---\n%s\n--- want ---\n%s\n' "$got" "$want" >&2
    exit 1
fi
printf 'PASS ok_std_num_p2\n'
