#!/bin/sh
# Fifth Opus review (reviews/opus-review-5.md) reproducers, fixed in round 5.
#   ok_*.sc    builds; the C builds as C99 with -Werror -pedantic and runs clean under ASan and UBSan
#   err_*.sc   first line `// expect: TEXT` (fixed text); the build exits 1 and stderr has TEXT,
#              and no C file is written
#   trap_*.sc  first line `// trap: TEXT`; the C runs under -fsanitize=float-cast-overflow,undefined;
#              exit 2, output has TEXT
#   fail_*.sc  first line `// expect: fail LAW`, second line `// counter: VALUE`; --check-obligations
#              exits 1, the law is reported as not holding, and its counterexample is x = VALUE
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
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror $san -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(head -c 400 "$tmp/cc")"; continue
    fi
    lsan=
    grep -q '^// leaks: ' "$f" && lsan=detect_leaks=0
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
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/e")"; continue
    fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all \
            -o "$tmp/$name.bin" "$tmp/$name.c" 2>"$tmp/cc"; then
        fail=$((fail + 1)); echo "FAIL $name: C does not build: $(head -c 400 "$tmp/cc")"; continue
    fi
    rc=0; "$tmp/$name.bin" >"$tmp/run" 2>&1 || rc=$?
    if [ "$rc" -eq 2 ] && grep -qF -- "$want" "$tmp/run"; then pass=$((pass + 1)); echo "PASS $name (trap: $want)"
    else fail=$((fail + 1)); echo "FAIL $name: exit $rc, want trap '$want': $(head -c 300 "$tmp/run")"; fi
done

for f in "$here"/err_*.sc; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    rm -f "$tmp/$name.c"
    "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || rc=$?
    if [ "$rc" -eq 1 ] && grep -qF -- "$want" "$tmp/e" && [ ! -f "$tmp/$name.c" ]; then
        pass=$((pass + 1)); echo "PASS $name ($want)"
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc want '$want': $(head -c 300 "$tmp/e")"
    fi
done

for f in "$here"/fail_*.sc; do
    [ -f "$f" ] || continue
    name=$(basename "$f")
    law=$(sed -n '1s#^// expect: fail ##p' "$f")
    counter=$(sed -n '2s#^// counter: ##p' "$f")
    rc=0
    "$safec" --check-obligations "$f" >"$tmp/o" 2>"$tmp/e" || rc=$?
    if [ "$rc" -eq 1 ] && grep -qF "error[L001]: law '$law' does not hold" "$tmp/e" \
            && grep -qE "counterexample: x = $counter( |\$)" "$tmp/e"; then
        pass=$((pass + 1)); echo "PASS $name (law $law fails at x = $counter)"
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc: $(head -c 300 "$tmp/e")"
    fi
done

echo "review5 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
