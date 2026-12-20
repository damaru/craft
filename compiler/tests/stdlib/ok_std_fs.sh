#!/bin/sh
# Runtime test for std/fs: TempDir, File I/O, copy through rw.write_all,
# metadata, permissions, links and list_dir.  The only external blocker still
# allowed to SKIP is the sibling-owned fmt.sc lowering gap.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_fs.sc"
SCRATCH=$(sc_scratch ok_std_fs)
sc_trap_rm "$SCRATCH"
out=$("$(sc_safec)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    case "$out" in
        *"cannot lower fmt.sc"*)
            printf 'SKIP ok_std_fs: sibling-owned fmt.sc lowering blocker\n'
            exit 0
            ;;
        *)
            printf 'FAIL ok_std_fs: build failed:\n%s\n' "$out" >&2
            exit 1
            ;;
    esac
fi
"$SCRATCH/prog" >"$SCRATCH/run.out" 2>"$SCRATCH/run.err"
prc=$?
if [ "$prc" -ne 0 ]; then
    printf 'FAIL ok_std_fs: program exited %s\n' "$prc" >&2
    cat "$SCRATCH/run.out" "$SCRATCH/run.err" >&2
    exit 1
fi
want=$(printf '%s' 'fs ok 5 3')
got=$(cat "$SCRATCH/run.out")
if [ "$got" != "$want" ]; then
    printf 'FAIL ok_std_fs: stdout [%s], wanted [%s]\n' "$got" "$want" >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
if [ -s "$SCRATCH/run.err" ]; then
    printf 'FAIL ok_std_fs: unexpected stderr:\n' >&2
    cat "$SCRATCH/run.err" >&2
    exit 1
fi
printf 'PASS ok_std_fs\n'
