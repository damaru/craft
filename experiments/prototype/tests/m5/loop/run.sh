#!/bin/sh
# M5 loops: while through the default emit path (type check, obligations, lowering).
#   ok_*.sc   exit 0 and C is written
#   err_*.sc  exit 1 and error[CODE] for the code in the first line (// expect: CODE)
#             via --check-obligations: the type checker rejects a write through a shared
#             borrow (E003) before the borrow checker runs, so the obligation check is used.
# err_while_free_then_use must also name the loop it came through (back-edge).

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    rm -f "$tmp/out.c"
    if "$safec" --emit-c "$f" "$tmp/out.c" >"$tmp/out" 2>"$tmp/err" && [ -f "$tmp/out.c" ]; then
        pass=$((pass + 1)); echo "PASS $name"
    else
        fail=$((fail + 1)); echo "FAIL $name: $(cat "$tmp/err")"
    fi
done

for f in "$here"/err_*.sc; do
    name=$(basename "$f")
    want=$(sed -n '1s#^// expect: ##p' "$f")
    rc=0
    rm -f "$tmp/out.c"
    "$safec" --check-obligations "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    if [ "$rc" -eq 1 ] && grep -q "^error\[$want\]" "$tmp/err"; then
        if [ "$name" = err_while_free_then_use.sc ] && ! grep -q "back-edge of the loop" "$tmp/err"; then
            fail=$((fail + 1)); echo "FAIL $name: no loop named in the report"
        else
            pass=$((pass + 1)); echo "PASS $name ($want)"
        fi
    else
        fail=$((fail + 1)); echo "FAIL $name rc=$rc want $want: $(cat "$tmp/err")"
    fi
done

echo "M5 loop tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
