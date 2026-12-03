#!/bin/sh
# Integer arithmetic lowering (spec 4.1, Q19). Each ok_*.sc is built by the default build, the C
# is compiled as C99 with -Werror and -fsanitize=undefined (no recovery), and run: exit 0 means
# every check in the program holds and UBSan reported nothing.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    if ! "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all \
            -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(cat "$tmp/cc")"; continue
    fi
    "$tmp/$name.bin" >"$tmp/run" 2>&1; rc=$?
    if [ "$rc" -ne 0 ]; then
        fail=$((fail + 1)); echo "FAIL $name: exit $rc: $(head -c 300 "$tmp/run")"
    else
        pass=$((pass + 1)); echo "PASS $name (wraps, no UBSan report)"
    fi
done

echo "arith tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
