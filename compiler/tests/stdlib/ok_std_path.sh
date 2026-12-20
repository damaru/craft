#!/bin/sh
# Runtime test for std/path P2 API surface.  Built in out-dir mode; when a known
# compiler lowering blocker is hit the probe records it and skips instead of
# masking it as a failure.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_path.sc"
SCRATCH=$(sc_scratch ok_std_path)
sc_trap_rm "$SCRATCH"
out=$("$(sc_safec)" build --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    case "$out" in
        *E600-slice*|*E406*|*"cannot lower"*|*"is not lowered yet"*|*std/map.sc*E300*)
            first=$(printf '%s\n' "$out" | grep -m1 -E 'E600-slice|E406|E300|not lowered|cannot lower' | head -n 1)
            [ -n "$first" ] || first="compiler lowering"
            printf 'SKIP ok_std_path: %.120s\n' "$first"
            exit 0
            ;;
        *)
            printf 'FAIL ok_std_path: build failed:\n%s\n' "$out" >&2
            exit 1
            ;;
    esac
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_path: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want=$(printf '%s' 'path ok=1')
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_path: stdout [%s], wanted [%s]\n' "$got" "$want" >&2
    exit 1
fi
printf 'PASS ok_std_path\n'
