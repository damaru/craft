#!/bin/sh
# Laws at declared widths (spec 4.1; decision 5 and the user decision on law arithmetic).
#   pass_*.sc  first line `// expect: pass NAME`: the law is TESTED, exit 0
#   fail_*.sc  first line `// expect: fail NAME`: error[L001] names the law, and the counterexample
#              is the value given in the second line `// counter: VALUE`
#   typeerr_*.sc first line `// expect: TEXT`: the checker rejects the law with TEXT (exit 1)
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/pass_*.sc "$here"/fail_*.sc; do
    name=$(basename "$f")
    set -- $(sed -n '1s#^// expect: ##p' "$f")
    want=$1
    law=$2
    counter=$(sed -n '2s#^// counter: ##p' "$f")
    rc=0
    "$safec" --check-obligations "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    ok=0
    if [ "$want" = pass ]; then
        [ "$rc" -eq 0 ] && grep -q "law '$law' TESTED, not proved" "$tmp/out" && ok=1
    else
        [ "$rc" -eq 1 ] && grep -q "^error\[L001\]: law '$law' does not hold$" "$tmp/err" \
            && grep -q "^  counterexample: x = $counter\$" "$tmp/err" && ok=1
    fi
    if [ "$ok" -eq 1 ]; then pass=$((pass + 1)); echo "PASS $name"
    else fail=$((fail + 1)); echo "FAIL $name rc=$rc: $(head -c 300 "$tmp/err")"; fi
done

for f in "$here"/typeerr_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    "$safec" "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q -- "$want" "$tmp/err"; then pass=$((pass + 1)); echo "PASS $name ($want)"
    else fail=$((fail + 1)); echo "FAIL $name rc=$rc: $(head -c 300 "$tmp/err")"; fi
done

echo "law width tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
