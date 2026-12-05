#!/bin/sh
# Borrow gate (review finding): the default build must not emit C for a program that the
# obligation checker rejects, nor for one it refuses as outside its subset. --skip-borrow is
# the only way to lower such a program, and it is used only by the lowering tests (M3, M4).
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
repo=$(cd "$root/.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0; fail=0
check() { if [ "$2" = "$3" ]; then pass=$((pass+1)); echo "PASS $1"; else fail=$((fail+1)); echo "FAIL $1: $4"; fi; }

# 1. A use after free is rejected: no C is written.
rm -f "$tmp/uaf.c"
"$safec" --emit-c "$here/uaf.sc" "$tmp/uaf.c" >"$tmp/o" 2>"$tmp/e"; rc=$?
check "uaf: default build refuses" "$rc" 1 "rc=$rc"
check "uaf: no C written" "$([ -f "$tmp/uaf.c" ] && echo written || echo none)" none "C was written"
check "uaf: reports E002" "$(grep -c 'E002' "$tmp/e")" 1 "$(cat "$tmp/e")"

# 2. examples/cat.sc: now inside the borrow subset (while and match are both handled), so the
#    default build accepts it and writes C that builds with -Werror.
rm -f "$tmp/cat.c"
"$safec" --emit-c "$root/tests/legacy/cat.sc" "$tmp/cat.c" >"$tmp/o" 2>"$tmp/e"; rc=$?
check "cat: accepted by the default build" "$rc" 0 "rc=$rc $(cat "$tmp/e")"
check "cat: C written" "$([ -f "$tmp/cat.c" ] && echo written || echo none)" written "no C written"
check "cat: no subset refusal" "$(grep -c 'not in the M5 borrow subset' "$tmp/e")" 0 "$(cat "$tmp/e")"

# 3. --skip-borrow lowers cat.sc (lowering-only path).
"$safec" --skip-borrow --emit-c "$root/tests/legacy/cat.sc" "$tmp/cat2.c" >"$tmp/o" 2>"$tmp/e"; rc=$?
check "cat: lowering-only path works" "$rc" 0 "rc=$rc $(cat "$tmp/e")"

echo "gate tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
