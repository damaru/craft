#!/bin/sh
# M3 tests (C99 lowering, experiment E1).
#   ok_*.sc of tests/m2 and examples/cat.sc: lowered with --emit-c, then the C
#            compiles with cc -std=c99 -Wall -Wextra -pedantic -Werror (no output).
#   cat:     examples/cat.sc is lowered, linked into a binary, and compared with
#            /bin/cat on the eight inputs of spike-cat.md section 8.
#   err:     a program that fails type checks is not lowered: exit 1, no output file.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
repo=$(cd "$root/.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0
cflags="-std=c99 -Wall -Wextra -pedantic -Werror"

report_ok() {
    pass=$((pass + 1))
    echo "PASS $1"
}

report_bad() {
    fail=$((fail + 1))
    echo "FAIL $1: $2"
}

# lower_cc FILE NAME: lowers FILE to tmp/NAME.c and compiles it as C99 with no warnings.
lower_cc() {
    rc=0
    "$safec" --skip-borrow --emit-c "$1" "$tmp/$2.c" >"$tmp/out" 2>"$tmp/err" || rc=$?
    if [ "$rc" -ne 0 ]; then
        report_bad "$2" "lowering exit $rc: $(cat "$tmp/err")"
        return
    fi
    if cc $cflags -c -o "$tmp/$2.o" "$tmp/$2.c" 2>"$tmp/cc.err"; then
        report_ok "lower and cc -std=c99 $(basename "$1")"
    else
        report_bad "$2" "C compile failed: $(head -5 "$tmp/cc.err")"
    fi
}

for f in "$here"/../m2/ok_*.sc; do
    lower_cc "$f" "m2_$(basename "$f" .sc)"
done
lower_cc "$root/tests/legacy/cat.sc" cat_src

cat_c="$tmp/cat.c"
cat_bin="$tmp/cat"
rc=0
"$safec" --skip-borrow --emit-c "$root/tests/legacy/cat.sc" "$cat_c" >"$tmp/out" 2>"$tmp/err" || rc=$?
if [ "$rc" -ne 0 ] || ! cc $cflags -o "$cat_bin" "$cat_c" 2>"$tmp/cc.err"; then
    report_bad "cat binary" "build failed: $(cat "$tmp/err") $(head -5 "$tmp/cc.err" 2>/dev/null)"
    echo "M3 tests: $pass passed, $fail failed"
    exit 1
fi

printf 'abc\n' >"$tmp/small"
printf '0123456789' >"$tmp/ten"
: >"$tmp/empty"
printf 'second file\n' >"$tmp/two"
head -c 102400 /dev/urandom >"$tmp/big"

# cmp_run NAME STDIN ARGS...: cat and /bin/cat must print the same bytes and exit the same way.
cmp_run() {
    name=$1
    in=$2
    shift 2
    "$cat_bin" "$@" <"$in" >"$tmp/got" 2>"$tmp/got.err"
    grc=$?
    /bin/cat "$@" <"$in" >"$tmp/want" 2>"$tmp/want.err"
    wrc=$?
    if [ "$wrc" -ne 0 ]; then
        report_bad "$name" "/bin/cat exited $wrc"
    elif cmp -s "$tmp/got" "$tmp/want" && [ "$grc" -eq "$wrc" ]; then
        report_ok "cat: $name"
    else
        report_bad "cat: $name" "output or exit differs (exit $grc, want $wrc)"
    fi
}

cmp_run "stdin, no arguments" "$tmp/small"
cmp_run "- as stdin" "$tmp/small" -
cmp_run "one small file" "$tmp/small" "$tmp/small"
cmp_run "100 KB file" "$tmp/small" "$tmp/big"
cmp_run "two files in order" "$tmp/small" "$tmp/small" "$tmp/two"
cmp_run "empty file" "$tmp/small" "$tmp/empty"
cmp_run "10-byte file" "$tmp/small" "$tmp/ten"

"$cat_bin" "$tmp/nosuch" >"$tmp/got" 2>"$tmp/got.err"
rc=$?
if [ "$rc" -eq 1 ] && [ ! -s "$tmp/got" ] && grep -qF "nosuch" "$tmp/got.err"; then
    report_ok "cat: missing file (status 1, name on stderr)"
else
    report_bad "cat: missing file" "exit $rc, stderr: $(cat "$tmp/got.err")"
fi

rc=0
"$safec" --skip-borrow --emit-c "$here/../m2/err_arity.sc" "$tmp/bad.c" >"$tmp/out" 2>"$tmp/err" || rc=$?
if [ "$rc" -eq 1 ] && [ ! -e "$tmp/bad.c" ]; then
    report_ok "type error: no C is written"
else
    report_bad "type error" "expected exit 1 and no output, got exit $rc"
fi

echo "M3 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
