#!/bin/sh
# derive_dyn checked u64 conversion traps with the field and value in the message.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/ok_std_derive_dyn_overflow.craft"
SCRATCH=$(sc_scratch ok_std_derive_dyn_overflow)
sc_trap_rm "$SCRATCH"
out=$("$(sc_craft)" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" "$FIX" -o "$SCRATCH/prog" 2>&1)
rc=$?
if [ "$rc" -ne 0 ]; then
    printf 'FAIL ok_std_derive_dyn_overflow: build failed:\n%s\n' "$out" >&2
    exit 1
fi
"$SCRATCH/prog" >"$SCRATCH/out" 2>"$SCRATCH/err"
prc=$?
if [ "$prc" -ne 134 ]; then
    printf 'FAIL ok_std_derive_dyn_overflow: exit %s, wanted 134\n' "$prc" >&2
    cat "$SCRATCH/err" >&2
    exit 1
fi
if ! grep -qF 'derive_dyn: P.n: value 18446744073709551615 exceeds i64' "$SCRATCH/err"; then
    printf 'FAIL ok_std_derive_dyn_overflow: missing message: %s\n' \
        "$(tr '\n' ' ' <"$SCRATCH/err")" >&2
    exit 1
fi
printf 'PASS ok_std_derive_dyn_overflow\n'
