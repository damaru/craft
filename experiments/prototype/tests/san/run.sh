#!/bin/sh
# Sanitizer run (triage m10, m8): the compiler itself is built with AddressSanitizer and
# UndefinedBehaviorSanitizer, and the VM-driven suites (m3, m4) run with that binary. Any sanitizer
# report makes the suite fail.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

cc -std=c11 -Wall -Wextra -Wpedantic -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
    -o "$tmp/safec_san" "$root"/src/*.c 2>"$tmp/cc" || { echo "FAIL cannot build sanitized compiler: $(cat "$tmp/cc")"; exit 1; }

for suite in m3 m4; do
    if SAFEC="$tmp/safec_san" ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
            sh "$root/tests/$suite/run.sh" >"$tmp/$suite.out" 2>"$tmp/$suite.err"; then
        if grep -q "runtime error\|AddressSanitizer\|LeakSanitizer" "$tmp/$suite.out" "$tmp/$suite.err"; then
            fail=$((fail + 1)); echo "FAIL $suite: sanitizer report"
        else
            pass=$((pass + 1)); echo "PASS $suite passes under ASan and UBSan"
        fi
    else
        fail=$((fail + 1)); echo "FAIL $suite under sanitizers: $(tail -n 5 "$tmp/$suite.out")"
    fi
done

echo "sanitizer tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
