#!/bin/sh
# Runtime test for std/io: builds in isolated sci/out dirs and asserts the exact result.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_io.craft"
SCRATCH=$(sc_scratch ok_std_io)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_io: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_io: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want=$(printf 'n=42\n7 8\na 7 9\nbuf')
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_io: stdout [%s], wanted [%s]\n' "$got" "$want" >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
if [ -s "$SCRATCH/run.err" ]; then
    printf 'FAIL ok_std_io: unexpected stderr:\n' >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
printf 'PASS ok_std_io\n'
