#!/bin/sh
# Regression test for ISS-215: cinctool --names= with a long comma-separated
# list used to abort under ASan (the names array was sized from argc while a
# single --names= argument yields any number of tokens).  The tool is run in
# the build configuration's binary, so the debug/CI configuration exercises
# it under AddressSanitizer and UBSan.
#
#   sh tests/tools/cinctool.sh [PATH/TO/cinctool]

set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
TOOL=${1:-$ROOT/build/tools/cinctool}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-cinctool.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

fail() {
    printf 'FAIL cinctool: %s\n' "$*" >&2
    exit 1
}

[ -x "$TOOL" ] || fail "no cinctool binary at $TOOL"

printf 'int n0;\nint n1;\nint n39;\nint other;\n' >"$TMP/h.h"

# 40 names in one argument: the original reproducer (the old array held argc
# slots, which for this command line is 5).
names=
i=0
while [ "$i" -lt 40 ]; do
    names=${names:+$names,}n$i
    i=$((i + 1))
done
"$TOOL" "$TMP/h.h" --no-macros --names="$names" >"$TMP/out" 2>"$TMP/err" ||
    fail "40-name run failed: $(tail -n 1 "$TMP/err")"
# The output carries a `decl` record for the reader and an `xlate` record for
# the translator (M2f f20); --names selects three declarations in both.
[ "$(grep -c '^decl ' "$TMP/out")" -eq 3 ] ||
    fail "40-name run showed $(grep -c '^decl ' "$TMP/out") decls, wanted 3"
[ "$(grep -c '^xlate ' "$TMP/out")" -eq 3 ] ||
    fail "40-name run showed $(grep -c '^xlate ' "$TMP/out") translated defs, wanted 3"
grep -q 'decl kind=var name=n0 ' "$TMP/out" || fail "n0 was not selected"
grep -q 'decl kind=var name=n1 ' "$TMP/out" || fail "n1 was not selected"
grep -q 'decl kind=var name=n39 ' "$TMP/out" || fail "n39 was not selected"
if grep -E -q '^(decl|xlate) .*name=other ' "$TMP/out"; then
    fail "an unrequested name was shown"
fi

# A list large enough to grow the array more than once.
names=
i=0
while [ "$i" -lt 2000 ]; do
    names=${names:+$names,}n$i
    i=$((i + 1))
done
"$TOOL" "$TMP/h.h" --no-macros --names="$names" >"$TMP/out2" 2>"$TMP/err2" ||
    fail "2000-name run failed: $(tail -n 1 "$TMP/err2")"
[ "$(grep -c '^decl ' "$TMP/out2")" -eq 3 ] ||
    fail "2000-name run showed $(grep -c '^decl ' "$TMP/out2") decls, wanted 3"

# --names also matches the C tag of a translated struct (ISS-656).
printf 'struct VecBox { int x; };\n' >"$TMP/t.h"
"$TOOL" "$TMP/t.h" --no-macros --names=VecBox >"$TMP/out3" 2>"$TMP/err3" ||
    fail "tag-name run failed: $(tail -n 1 "$TMP/err3")"
grep -q '^decl kind=struct name=VecBox ' "$TMP/out3" ||
    fail "--names=VecBox did not show the decl"
grep -q '^xlate kind=struct name=struct_VecBox ' "$TMP/out3" ||
    fail "--names=VecBox did not show the xlate struct_VecBox"
printf 'cinctool: ok\n'
