#!/bin/sh
# M1 tests.
#   ok_*.sc  must parse: exit 0 and a non-empty dump on stdout.
#   err_*.sc must be rejected: exit 1 and "FILE:N: syntax error" on stderr,
#            where N comes from the first line "// expect: line N".
#   The spec examples (spec/examples/*.sc) are checked by
#   experiments/check-examples.sh, which reports how many of them parse.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

report_ok() {
    pass=$((pass + 1))
    echo "PASS $1"
}

report_bad() {
    fail=$((fail + 1))
    echo "FAIL $1: $2"
}

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    if "$safec" --dump "$f" >"$tmp/out" 2>"$tmp/err" && [ -s "$tmp/out" ]; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 0 and a dump: $(cat "$tmp/err")"
    fi
done

for f in "$here"/err_*.sc; do
    name=$(basename "$f")
    IFS= read -r first <"$f"
    case $first in
        "// expect: line "*) n=${first#"// expect: line "} ;;
        *) report_bad "$name" "first line must be '// expect: line N'"; continue ;;
    esac
    case $n in
        ''|*[!0-9]*) report_bad "$name" "bad line number '$n'"; continue ;;
    esac
    rc=0
    "$safec" "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    msg=$(cat "$tmp/err")
    case $msg in
        *":$n: syntax error"*) line_ok=1 ;;
        *) line_ok=0 ;;
    esac
    if [ "$rc" -eq 1 ] && [ "$line_ok" -eq 1 ]; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 1 and line $n, got exit $rc: $msg"
    fi
done

echo "M1 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
