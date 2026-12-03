#!/bin/sh
# Zero-length arrays, leading-zero literals and variadic extra types (spec 4.3, Q35, 13.3). Default build.
#   ok_*.sc   first line `// exit: N`: lowered, built as C99 with -Werror, exits N
#   err_*.sc  first line `// expect: TEXT`: the build exits 1 and stderr has TEXT
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// exit: ##p' "$f")
    if ! "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(cat "$tmp/cc")"; continue
    fi
    "$tmp/$name.bin" >/dev/null 2>&1; rc=$?
    if [ "$rc" -eq "$want" ]; then pass=$((pass + 1)); echo "PASS $name (exit $rc)"
    else fail=$((fail + 1)); echo "FAIL $name: exit $rc, want $want"; fi
done

for f in "$here"/err_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q -- "$want" "$tmp/e"; then pass=$((pass + 1)); echo "PASS $name ($want)"
    else fail=$((fail + 1)); echo "FAIL $name rc=$rc want '$want': $(cat "$tmp/e")"; fi
done

echo "array tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
