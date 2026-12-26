#!/bin/sh
# Focused std/sync tests: Error messages, Channel(String) and error payloads,
# guard mutation, and constant Mutex/RwLock/Condvar constructors.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_sync_extra "$F/ok_std_sync_extra.craft" --exit 0 --out "" || fail=1
std_case ok_std_sync_const "$F/ok_std_sync_const.craft" --exit 0 --out "" || fail=1

CRAFT=$(sc_craft)
if [ ! -x "$CRAFT" ]; then
    printf 'FAIL ok_std_sync_const_gen: no craft binary at %s\n' "$CRAFT" >&2
    exit 2
fi
tmp=$(sc_scratch "stdlib-ok_std_sync_const_gen") || exit 2
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
sc_rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --keep-c --sci-dir "$tmp/sci" \
    --build-dir "$tmp/build" "$F/ok_std_sync_const.craft" -o "$tmp/prog" \
    >"$tmp/build.out" 2>"$tmp/build.err" || sc_rc=$?
if [ "$sc_rc" -ne 0 ]; then
    printf 'FAIL ok_std_sync_const_gen: craft build exited %s: %s\n' \
        "$sc_rc" "$(tr '\n' ' ' <"$tmp/build.err")" >&2
    fail=1
else
    for pat in "SC_MUTEX_INIT" "SC_RWLOCK_INIT" "SC_COND_INIT"; do
        if ! grep -qF -- "$pat" "$tmp/build"/*.c; then
            printf 'FAIL ok_std_sync_const_gen: generated C lacks [%s]\n' "$pat" >&2
            fail=1
        fi
    done
fi
exit "$fail"
