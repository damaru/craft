#!/bin/sh
# Regression for issue 8: BufReader.read_line returns after a newline while the
# input pipe remains open (the old bulk fread blocked until EOF/8 KiB).
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_stdin_line.craft"
SCRATCH=$(sc_scratch ok_std_stdin_line)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
if [ "$?" -ne 0 ]; then
    printf 'FAIL ok_std_stdin_line: build failed:\n%s\n' "$out" >&2
    exit 1
fi
mkfifo "$SCRATCH/fifo"
{ printf 'hello\n'; sleep 3; } > "$SCRATCH/fifo" &
wpid=$!
timeout 2 "$SCRATCH/prog" < "$SCRATCH/fifo" > "$SCRATCH/out" 2> "$SCRATCH/err"
rc=$?
kill "$wpid" 2>/dev/null || true
wait "$wpid" 2>/dev/null || true
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_stdin_line: exit %s\n' "$rc" >&2
    exit 1
fi
if [ "$(cat "$SCRATCH/out")" != "6" ]; then
    printf 'FAIL ok_std_stdin_line: output was %s\n' "$(cat "$SCRATCH/out")" >&2
    exit 1
fi
printf 'PASS ok_std_stdin_line\n'
