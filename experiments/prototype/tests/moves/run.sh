#!/bin/sh
# Moves and reassignment (spec 10.2, 10.3). Default build only (no --skip-borrow).
#   err_*.sc  first line `// expect: CODE`; the default build exits 1 and prints error[CODE]
#   ok_*.sc   the default build writes C; that C builds as C99 and runs clean under ASan and UBSan
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    rm -f "$tmp/out.c" "$tmp/out"
    if ! "$safec" --emit-c "$f" "$tmp/out.c" >"$tmp/out.txt" 2>"$tmp/err"; then
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/err")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
            -o "$tmp/out" "$tmp/out.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(cat "$tmp/cc")"; continue
    fi
    if "$tmp/out" >"$tmp/run" 2>&1; then
        pass=$((pass + 1)); echo "PASS $name (C builds, runs clean under ASan/UBSan)"
    else
        fail=$((fail + 1)); echo "FAIL $name: runtime report: $(head -c 400 "$tmp/run")"
    fi
done

for f in "$here"/err_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    rm -f "$tmp/out.c"
    "$safec" --emit-c "$f" "$tmp/out.c" >"$tmp/out.txt" 2>"$tmp/err" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q "^error\[$want\]" "$tmp/err" && [ ! -f "$tmp/out.c" ]; then
        pass=$((pass + 1)); echo "PASS $name ($want)"
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc want $want: $(cat "$tmp/err")"
    fi
done

echo "move tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
