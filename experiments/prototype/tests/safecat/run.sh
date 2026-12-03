#!/bin/sh
# safe-cat (examples/safe-cat.sc) against /bin/cat. The program goes through the default emit
# path (no --skip-borrow), its C is built with -std=c99 -Wall -Wextra -pedantic -Werror, and
# each case is run with the same arguments and standard input as /bin/cat. stdout is compared
# with cmp, and the exit status with /bin/cat's. A missing file must give exit 1 and a stderr
# line that names the file.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
repo=$(cd "$root/.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0
ok() { pass=$((pass + 1)); echo "PASS $1"; }
bad() { fail=$((fail + 1)); echo "FAIL $1: $2"; }

# cmp_case NAME STDIN ARGS...: stdout and exit status equal /bin/cat's for the same input.
cmp_case() {
    name=$1
    inp=$2
    shift 2
    rc=0
    crc=0
    "$tmp/sc" "$@" <"$inp" >"$tmp/s.out" 2>"$tmp/s.err" || rc=$?
    /bin/cat "$@" <"$inp" >"$tmp/c.out" 2>"$tmp/c.err" || crc=$?
    if ! cmp -s "$tmp/s.out" "$tmp/c.out"; then
        bad "$name" "stdout differs from /bin/cat"
    elif [ "$rc" -ne "$crc" ]; then
        bad "$name" "exit $rc, /bin/cat exit $crc"
    else
        ok "$name"
    fi
}

if ! "$safec" --emit-c "$repo/examples/safe-cat.sc" "$tmp/sc.c" >"$tmp/o" 2>"$tmp/e"; then
    bad "safe-cat passes the default build" "$(cat "$tmp/e")"
    echo "safe-cat tests: $pass passed, $fail failed"
    exit 1
fi
ok "safe-cat passes the default build (no --skip-borrow)"

if ! cc -std=c99 -Wall -Wextra -pedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all \
        -o "$tmp/sc" "$tmp/sc.c" 2>"$tmp/cc"; then
    bad "generated C builds with -Werror" "$(cat "$tmp/cc")"
    echo "safe-cat tests: $pass passed, $fail failed"
    exit 1
fi
ok "generated C builds as C99 with -Wall -Wextra -pedantic -Werror, and every case runs under UBSan"

printf 'stdin text\n' >"$tmp/in"
printf 'hello\nworld\n' >"$tmp/a"
printf 'second file\n' >"$tmp/b"
: >"$tmp/empty"
seq 1 5000 >"$tmp/big"
cp /bin/sh "$tmp/bin"

cmp_case "no arguments copies stdin" "$tmp/in"
cmp_case "- copies stdin" "$tmp/in" -
cmp_case "one file" "$tmp/in" "$tmp/a"
cmp_case "two files" "$tmp/in" "$tmp/a" "$tmp/b"
cmp_case "- between two files" "$tmp/in" "$tmp/a" - "$tmp/b"
cmp_case "empty file" "$tmp/in" "$tmp/empty"
cmp_case "file larger than one chunk" "$tmp/in" "$tmp/big"
cmp_case "binary file" "$tmp/in" "$tmp/bin"
cmp_case "stdin larger than one chunk" "$tmp/big"
cmp_case "missing file among two good ones" "$tmp/in" "$tmp/a" "$tmp/missing" "$tmp/b"

rc=0
"$tmp/sc" "$tmp/missing" >"$tmp/m.out" 2>"$tmp/m.err" || rc=$?
if [ "$rc" -ne 1 ]; then
    bad "missing file alone: exit 1" "exit $rc"
elif ! grep -qF "$tmp/missing" "$tmp/m.err"; then
    bad "missing file alone: stderr names the file" "$(cat "$tmp/m.err")"
elif ! grep -q '^cat: ' "$tmp/m.err"; then
    bad "missing file alone: stderr starts with cat:" "$(cat "$tmp/m.err")"
else
    ok "missing file alone: exit 1, stderr names the file"
fi

echo "safe-cat tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
