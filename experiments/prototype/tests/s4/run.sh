#!/bin/sh
# Valid programs that used to fail to lower, and invalid programs that must be rejected (spec 4.2,
# 5, 8.4, 4.1). Default build.
#   ok_*.sc   first line `// exit: N`; the program is lowered, built as C99 with -Werror and
#             -fsanitize=undefined (rt.c supplies the foreign function), and exits N.
#   err_*.sc  first line `// expect: TEXT`; the build exits 1 and stderr has TEXT.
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
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all \
            -o "$tmp/$name.bin" "$tmp/$name.c" "$here/rt.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(cat "$tmp/cc")"; continue
    fi
    "$tmp/$name.bin" >"$tmp/run" 2>&1; rc=$?
    if [ "$rc" -ne "$want" ]; then
        fail=$((fail + 1)); echo "FAIL $name: exit $rc, want $want: $(head -c 300 "$tmp/run")"; continue
    fi
    case $name in
        ok_escapes.sc)
            if grep -qF 'ABC\012\011\000\\\"' "$tmp/$name.c" && grep -qF '8ULL' "$tmp/$name.c"; then
                pass=$((pass + 1)); echo "PASS $name (decoded bytes and length 8 in the C literal)"
            else fail=$((fail + 1)); echo "FAIL $name: decoded literal not in C: $(grep -F 'uint8_t' "$tmp/$name.c")"; fi ;;
        *) pass=$((pass + 1)); echo "PASS $name (exit $rc)" ;;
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

echo "s4 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
