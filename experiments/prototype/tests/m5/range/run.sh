#!/bin/sh
# M5 IN_RANGE: literal indices into [N]T are checked as obligations of origin range.
#   ok_*.sc   exit 0
#   err_*.sc  exit 1 and error[R001] with the index and the length; origin range.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/ok_*.sc; do
    if "$safec" --check-obligations "$f" >"$tmp/out" 2>"$tmp/err"; then
        pass=$((pass + 1)); echo "PASS $(basename "$f")"
    else
        fail=$((fail + 1)); echo "FAIL $(basename "$f"): $(cat "$tmp/err")"
    fi
done
for f in "$here"/err_*.sc; do
    rc=0
    "$safec" --check-obligations "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q "^error\[R001\]: index 4 is out of range for 'a' of length 4$" "$tmp/err" \
        && grep -q "^  origin:     range$" "$tmp/err"; then
        pass=$((pass + 1)); echo "PASS $(basename "$f")"
    else
        fail=$((fail + 1)); echo "FAIL $(basename "$f") rc=$rc: $(cat "$tmp/err")"
    fi
done

echo "M5 range tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
