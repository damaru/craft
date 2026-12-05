#!/bin/sh
# Small fixes (triage m1, m4, m5, S3d, S7b): default build.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
repo=$(cd "$root/.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0
san="-fsanitize=undefined -fno-sanitize-recover=all"

# m1: the inclusive range ending at UINT64_MAX traps at run time (exit 2, index out of range).
f="$here/trap_range_incl_max.sc"
if "$safec" --emit-c "$f" "$tmp/t.c" >/dev/null 2>"$tmp/e" && cc -std=c99 -Wall -Wextra -pedantic -Werror $san -o "$tmp/t" "$tmp/t.c" 2>"$tmp/cc"; then
    "$tmp/t" >/dev/null 2>"$tmp/r"; rc=$?
    if [ "$rc" -eq 2 ] && grep -q "index out of range" "$tmp/r"; then pass=$((pass + 1)); echo "PASS m1 inclusive range at UINT64_MAX traps"
    else fail=$((fail + 1)); echo "FAIL m1: exit $rc: $(cat "$tmp/r")"; fi
else
    fail=$((fail + 1)); echo "FAIL m1: $(cat "$tmp/e" "$tmp/cc" 2>/dev/null)"
fi

# m4: a successful build is silent (no stdout, no stderr).
"$safec" --emit-c "$here/../m2/ok_arith.sc" "$tmp/q.c" >"$tmp/qo" 2>"$tmp/qe"; rc=$?
if [ "$rc" -eq 0 ] && [ ! -s "$tmp/qo" ] && [ ! -s "$tmp/qe" ]; then pass=$((pass + 1)); echo "PASS m4 successful build prints nothing"
else fail=$((fail + 1)); echo "FAIL m4: rc=$rc out=$(cat "$tmp/qo") err=$(cat "$tmp/qe")"; fi

# S7b: deep nesting is a diagnostic, not a crash (exit 1, not a signal).
{
    printf 'fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {\n    return '
    i=0; while [ $i -lt 5000 ]; do printf -- '-'; i=$((i + 1)); done
    printf '1;\n}\n'
} >"$tmp/deep.sc"
"$safec" --emit-c "$tmp/deep.sc" "$tmp/deep.c" >"$tmp/do" 2>"$tmp/de"; rc=$?
if [ "$rc" -eq 1 ] && grep -q "nests too deeply" "$tmp/de"; then pass=$((pass + 1)); echo "PASS S7b deep nesting: diagnostic, exit 1"
else fail=$((fail + 1)); echo "FAIL S7b: rc=$rc $(head -c 200 "$tmp/de")"; fi

# S3d: each header appears once in the output for cat.sc.
"$safec" --emit-c "$root/tests/legacy/cat.sc" "$tmp/cat.c" >/dev/null 2>&1
dups=$(grep '^#include' "$tmp/cat.c" | sort | uniq -d | wc -l)
if [ "$dups" -eq 0 ]; then pass=$((pass + 1)); echo "PASS S3d every include appears once"
else fail=$((fail + 1)); echo "FAIL S3d: duplicate includes: $(grep '^#include' "$tmp/cat.c" | sort | uniq -d)"; fi

echo "s12 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
