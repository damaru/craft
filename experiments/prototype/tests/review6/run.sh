#!/bin/sh
# Sixth Opus review (reviews/opus-review-6.md) reproducers, fixed in round 6.
#   ok_*.sc    builds; the C builds as C99 with -Werror -pedantic and runs clean under ASan and UBSan
#              (leak detection on unless the file has a line `// leaks: off`)
#   err_*.sc   a line `// expect: TEXT`; the default build exits 1, stderr has TEXT, no C file is written
#              (a line `// check-obligations` runs --check-obligations instead; a line `// absent: TEXT`
#              means stderr must not have TEXT)
#   fail_*.sc  same as err_; a line `// counter: V` also requires `counterexample: x = V` (a law's witness)
#   trap_*.sc  first line `// trap: TEXT`; the default build succeeds, the C runs under
#              -fsanitize=undefined and exits 2 with TEXT in its output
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
    mode=--emit-c
    grep -q '^// check-obligations' "$f" && mode=--check-obligations
    if [ "$mode" = --emit-c ]; then
        "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || rc=$?
    else
        "$safec" --check-obligations "$f" >"$tmp/o" 2>"$tmp/e" || rc=$?
    fi
    counter=$(sed -n 's#^// counter: ##p' "$f" | head -n 1)
    absent=$(sed -n 's#^// absent: ##p' "$f")
    if [ -n "$absent" ] && grep -qF -- "$absent" "$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: unexpected '$absent': $(head -c 300 "$tmp/e")"
    elif [ -n "$counter" ] && ! grep -qE "counterexample: x = $counter( |\$)" "$tmp/e"; then
        fail=$((fail + 1)); echo "FAIL $name: want counterexample x = $counter: $(head -c 300 "$tmp/e")"
    elif [ "$rc" -eq 1 ] && grep -qF -- "$want" "$tmp/e" && [ ! -f "$tmp/$name.c" ]; then
        pass=$((pass + 1)); echo "PASS $name ($want)"
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc want '$want': $(head -c 300 "$tmp/e")"
    fi
done

echo "review6 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
