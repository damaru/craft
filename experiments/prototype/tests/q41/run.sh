#!/bin/sh
# Spec decisions Q41-Q46 (round 6, reviews/opus-review-6.md R6-02b, R6-03, R6-04, R6-06, R6-07,
# R6-11, R6-12): recursive release, owner places, assignment to a live owner, owned elements and
# declarations, include once, floats at compile time.
#   ok_*.sc    the default build writes C; the C builds as C99 and runs clean under ASan and UBSan,
#              with leak detection on unless the file has a line `// leaks: off`
#   err_*.sc   line `// expect: TEXT`; the default build exits 1, stderr has TEXT, no C is written
#   trap_*.sc  line 1 `// trap: TEXT`; the C runs under UBSan and exits 2 with TEXT in its output
#   any file may have `// c-before: A ; B`: in the generated C the first A precedes the first B
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0
san="-fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all"

for f in "$here"/ok_*.sc; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    if ! "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: $(head -c 400 "$tmp/e")"; continue
    fi
    order=$(sed -n 's#^// c-before: ##p' "$f" | head -n 1)
    if [ -n "$order" ]; then
        a=$(echo "$order" | sed 's# ; .*##')
        b=$(echo "$order" | sed 's#.* ; ##')
        la=$(grep -F -n -- "$a" "$tmp/$name.c" | head -n 1 | cut -d: -f1)
        lb=$(grep -F -n -- "$b" "$tmp/$name.c" | head -n 1 | cut -d: -f1)
        if [ -z "$la" ] || [ -z "$lb" ] || [ "$la" -ge "$lb" ]; then
            fail=$((fail + 1)); echo "FAIL $name: want '$a' before '$b' in C (lines '$la' '$lb')"; continue
        fi
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror $san -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(head -c 400 "$tmp/cc")"; continue
    fi
    lsan=
    grep -q '^// leaks: off' "$f" && lsan=detect_leaks=0
    if ASAN_OPTIONS=$lsan "$tmp/$name.bin" >"$tmp/run" 2>&1; then
        pass=$((pass + 1)); echo "PASS $name"
    else
        fail=$((fail + 1)); echo "FAIL $name: runtime report: $(head -c 400 "$tmp/run")"
    fi
done

for f in "$here"/trap_*.sc; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    want=$(sed -n '1s#^// trap: ##p' "$f")
    if ! "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: $(head -c 400 "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all \
            -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(head -c 400 "$tmp/cc")"; continue
    fi
    rc=0; "$tmp/$name.bin" >"$tmp/run" 2>&1 || rc=$?
    if [ "$rc" -eq 2 ] && grep -qF -- "$want" "$tmp/run"; then pass=$((pass + 1)); echo "PASS $name (trap: $want)"
    else fail=$((fail + 1)); echo "FAIL $name: exit $rc, want trap '$want': $(head -c 300 "$tmp/run")"; fi
done

for f in "$here"/err_*.sc "$here"/fail_*.sc; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    want=$(sed -n 's#^// expect: ##p' "$f" | head -n 1)
    rc=0
    rm -f "$tmp/$name.c"
    "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || rc=$?
    if [ "$rc" -eq 1 ] && grep -qF -- "$want" "$tmp/e" && [ ! -f "$tmp/$name.c" ]; then
        pass=$((pass + 1)); echo "PASS $name ($want)"
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc want '$want': $(head -c 300 "$tmp/e")"
    fi
done

echo "q41 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
