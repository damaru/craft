#!/bin/sh
# Runtime test for std/process: builds in isolated sci/out dirs and asserts the exact result.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_process.craft"
SCRATCH=$(sc_scratch ok_std_process)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_process: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_process: program exited %s\n' "$prc" >&2
    exit 1
fi
printf 'PASS ok_std_process\n'
