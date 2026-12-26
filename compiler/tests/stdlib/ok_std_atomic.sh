#!/bin/sh
# std/atomic: constant initializers, width/signedness operations, bool logical
# fetch ops, storage layout in the generated C, and run-time ordering traps.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_atomic "$F/ok_std_atomic.craft" --exit 0 --out "" || fail=1
std_case ok_std_atomic_bad_load "$F/ok_std_atomic_bad_load.craft" \
    --trap --err-has "invalid memory ordering" || fail=1
std_case ok_std_atomic_bad_cas "$F/ok_std_atomic_bad_cas.craft" \
    --trap --err-has "invalid memory ordering" || fail=1

# The emitted C must embed the width-specific binding storage inside each
# Atomic(T) cell and use SC_ATOMICN_INIT for a constant Atomic.new.
CRAFT=$(sc_craft)
if [ ! -x "$CRAFT" ]; then
    printf 'FAIL ok_std_atomic_gen: no craft binary at %s\n' "$CRAFT" >&2
    exit 2
fi
tmp=$(sc_scratch "stdlib-ok_std_atomic_gen") || exit 2
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
sc_rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --keep-c --sci-dir "$tmp/sci" \
    --build-dir "$tmp/build" "$F/ok_std_atomic.craft" -o "$tmp/prog" \
    >"$tmp/build.out" 2>"$tmp/build.err" || sc_rc=$?
if [ "$sc_rc" -ne 0 ]; then
    printf 'FAIL ok_std_atomic_gen: craft build exited %s: %s\n' \
        "$sc_rc" "$(tr '\n' ' ' <"$tmp/build.err")" >&2
    fail=1
else
    for pat in "sc_atomic8_t val" "sc_atomic16_t val" \
               "sc_atomic32_t val" "sc_atomic64_t val" "SC_ATOMIC64_INIT("; do
        if ! grep -qF -- "$pat" "$tmp/build"/*.c; then
            printf 'FAIL ok_std_atomic_gen: generated C lacks [%s]\n' "$pat" >&2
            fail=1
        fi
    done
fi
exit "$fail"
