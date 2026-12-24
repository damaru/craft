#!/bin/sh
# Focused compile-time test for std/io.printf conversion argument types.
set -u
. "$(dirname "$0")/lib.sh"
FIX="$(dirname "$0")/fixtures/err_std_printf_type.craft"
out=$("$(sc_craft)" check "$FIX" 2>&1)
rc=$?
if [ "$rc" -eq 0 ]; then
    printf 'FAIL ok_std_io_printf_types: check unexpectedly succeeded\n' >&2
    exit 1
fi
for want in 'printf: %s expects str or String' 'printf: %c expects char' 'printf: %p expects a pointer'; do
    if ! printf '%s\n' "$out" | grep -qF "$want"; then
        printf 'FAIL ok_std_io_printf_types: missing [%s]:\n%s\n' "$want" "$out" >&2
        exit 1
    fi
done
printf 'PASS ok_std_io_printf_types\n'
