#!/bin/sh
# Division and remainder (spec 7.1, 14.2). Default build for every case.
#   ok_*.sc    builds, the C runs with exit 0 under -fsanitize=undefined (no recovery)
#   trap_*.sc  first line `// trap: TEXT`; builds, the program exits 2 and stderr has TEXT
#   err_*.sc   first line `// expect: TEXT`; the build exits 1 and stderr has TEXT
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0
san="-fsanitize=undefined -fno-sanitize-recover=all"

for f in "$here"/ok_*.sc "$here"/trap_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// trap: ##p' "$f")
    if ! "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror $san -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(cat "$tmp/cc")"; continue
    fi
    "$tmp/$name.bin" >"$tmp/run" 2>&1; rc=$?
    case $name in
        ok_*)
            if [ "$rc" -eq 0 ]; then pass=$((pass + 1)); echo "PASS $name"
            else fail=$((fail + 1)); echo "FAIL $name: exit $rc: $(head -c 300 "$tmp/run")"; fi ;;
        trap_*)
            if [ "$rc" -eq 2 ] && grep -q -- "$want" "$tmp/run"; then pass=$((pass + 1)); echo "PASS $name (trap: $want)"
            else fail=$((fail + 1)); echo "FAIL $name: exit $rc, want trap '$want': $(head -c 300 "$tmp/run")"; fi ;;
    esac
done

for f in "$here"/err_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q -- "$want" "$tmp/e"; then pass=$((pass + 1)); echo "PASS $name ($want)"
    else fail=$((fail + 1)); echo "FAIL $name rc=$rc want '$want': $(cat "$tmp/e")"; fi
done

echo "div tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
