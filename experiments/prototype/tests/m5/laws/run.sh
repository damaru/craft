#!/bin/sh
# M5 E4: laws through the same engine and printer as the borrow rules.
#   pass programs: exit 0, a TESTED line, no error.
#   fail programs: exit 1, one error[L001] naming the law, a counterexample, an expression, a
#                  domain and a span, in the same shape as the borrow report (obligation, origin).
# The header of each file is "// expect: pass NAME" or "// expect: fail NAME".

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

printf '%-20s %-6s %-6s %s\n' program expect got result
for f in "$here"/*.sc; do
    name=$(basename "$f" .sc)
    set -- $(sed -n '1s#^// expect: ##p' "$f")
    want=$1
    law=$2
    rc=0
    "$safec" --check-obligations "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    ok=0
    if [ "$want" = pass ]; then
        if [ "$rc" -eq 0 ] && grep -q "law '$law' TESTED, not proved" "$tmp/out" && [ ! -s "$tmp/err" ]; then
            ok=1
        fi
    else
        if [ "$rc" -eq 1 ] \
            && grep -q "^error\[L001\]: law '$law' does not hold$" "$tmp/err" \
            && grep -q "^  --> .*$name.sc:[0-9]*:1$" "$tmp/err" \
            && grep -q "^  obligation: USER($law, " "$tmp/err" \
            && grep -q "^  origin:     law$" "$tmp/err" \
            && grep -q "^  counterexample: x = " "$tmp/err" \
            && grep -q "^  expression: " "$tmp/err" \
            && grep -q "^  domain: " "$tmp/err"; then
            ok=1
        fi
    fi
    if [ "$ok" -eq 1 ]; then
        pass=$((pass + 1))
        res=PASS
    else
        fail=$((fail + 1))
        res=FAIL
    fi
    printf '%-20s %-6s %-6s %s\n' "$name" "$want $law" "rc=$rc" "$res"
done

echo "E4 laws: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
