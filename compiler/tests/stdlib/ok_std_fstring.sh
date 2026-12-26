#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_fstring.craft"
SCRATCH=$(sc_scratch ok_std_fstring)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_fstring: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_fstring: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want=$(printf 'hello craft n=42 add=8\ndbg="craft" hex=2a HEX=2A bin=101010\nw=[   42] z=[0042] c=[ 42  ] fill=[***7] f=[0.3333]\np=3 if=yes braces={{ok}}\nraw\\ncraft\\t\nline1\nline2\tA\nquoted=42\nfold= 42 hex=2a dbg=\"q\"\nprint=42 interp=7+42=49 hex=2a w=[  42]')
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_fstring: stdout [%s], wanted [%s]\n' "$got" "$want" >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
if [ -s "$SCRATCH/run.err" ]; then
    printf 'FAIL ok_std_fstring: unexpected stderr:\n' >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
printf 'PASS ok_std_fstring\n'
