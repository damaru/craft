#!/bin/sh
# Runtime test for std/cli: builds in isolated sci/out dirs and asserts the exact result.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_cli.craft"
SCRATCH=$(sc_scratch ok_std_cli)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_cli: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_cli: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want=$(printf '%s' 'cli ok 3 fast 1')
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_cli: stdout [%s], wanted [%s]\n' "$got" "$want" >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
if [ -s "$SCRATCH/run.err" ]; then
    printf 'FAIL ok_std_cli: unexpected stderr:\n' >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
printf 'PASS ok_std_cli\n'
