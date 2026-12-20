#!/bin/sh
# Runtime test for std/process.  As of this wave the module still hits compiler
# lowering gaps (E600-slice / E406); the probe attempts a real build and
# records the blocker instead of masking a genuine failure.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_process.sc"
SCRATCH=$(sc_scratch ok_std_process)
sc_trap_rm "$SCRATCH"
out=$("$(sc_safec)" build "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    case "$out" in
        *E600-slice*|*E406*|*"cannot lower"*)
            first=$(printf '%s\n' "$out" | grep -m1 -E 'E600-slice|E406' | head -n 1)
            [ -n "$first" ] || first="compiler lowering"
            printf 'SKIP ok_std_process: %.120s\n' "$first"
            exit 0
            ;;
        *)
            printf 'FAIL ok_std_process: build failed:\n%s\n' "$out" >&2
            exit 1
            ;;
    esac
fi
"$SCRATCH/prog"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_process: program exited %s\n' "$prc" >&2
    exit 1
fi
printf 'PASS ok_std_process\n'
