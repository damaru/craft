#!/bin/sh
# Match arms in the borrow checker: each arm is a branch from the state before the match.
# ok_*: accepted by the default check. err_*: rejected, with the expected code on the first line.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
pass=0; fail=0
for f in "$here"/ok_*.sc; do
    "$safec" "$f" >/dev/null 2>&1; rc=$?
    if [ "$rc" -eq 0 ]; then pass=$((pass+1)); echo "PASS $(basename "$f")"
    else fail=$((fail+1)); echo "FAIL $(basename "$f"): rc=$rc"; fi
done
for f in "$here"/err_*.sc; do
    want=$(sed -n '1s#^// expect: ##p' "$f")
    "$safec" "$f" >/dev/null 2>/tmp/matchb.$$; rc=$?
    if [ "$rc" -eq 1 ] && grep -q "error\[$want\]" /tmp/matchb.$$; then
        pass=$((pass+1)); echo "PASS $(basename "$f") ($want)"
    else
        fail=$((fail+1)); echo "FAIL $(basename "$f"): rc=$rc want $want"
    fi
done
rm -f /tmp/matchb.$$
echo "match tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
