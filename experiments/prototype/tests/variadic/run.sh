#!/bin/sh
# Variadic foreign declarations (spec 13.3): parse, check, lower, and run against a C harness.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0; fail=0
ok() { pass=$((pass+1)); echo "PASS $1"; }
bad() { fail=$((fail+1)); echo "FAIL $1: $2"; }

# Valid programs: the default build (no --skip-borrow), build with the harness, and check the exit
# status.
for name in ok_call ok_extra_scalars; do
    "$safec" --emit-c "$here/$name.sc" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e" || { bad "$name lowers" "$(cat "$tmp/e")"; continue; }
    if ! grep -q 'sum_ints(int32_t n, \.\.\.)' "$tmp/$name.c"; then bad "$name prototype has ..." "$(grep sum_ints "$tmp/$name.c" | head -2)"; continue; fi
    if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -o "$tmp/$name" "$tmp/$name.c" "$here/rt.c" 2>"$tmp/cc"; then bad "$name compiles" "$(cat "$tmp/cc")"; continue; fi
    "$tmp/$name" >/dev/null 2>&1; rc=$?
    case $name in
        ok_call) [ "$rc" -eq 60 ] && ok "ok_call: sum_ints(3, 10, 20, 30) = 60" || bad "ok_call" "exit $rc, want 60" ;;
        ok_extra_scalars) [ "$rc" -eq 3 ] && ok "ok_extra_scalars: 1+2 + 0 = 3" || bad "ok_extra_scalars" "exit $rc, want 3" ;;
    esac
done

# Invalid programs: the default build must reject each with the expected message.
for f in "$here"/err_*.sc; do
    name=$(basename "$f" .sc)
    want=$(sed -n '1s#^// expect: ##p' "$f")
    "$safec" --emit-c "$f" "$tmp/$name.c" >"$tmp/o" 2>"$tmp/e"; rc=$?
    if [ "$rc" -eq 1 ] && grep -q -- "$want" "$tmp/e"; then ok "$name rejected: $want"
    else bad "$name" "rc=$rc, stderr: $(cat "$tmp/e")"; fi
done

echo "variadic tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
