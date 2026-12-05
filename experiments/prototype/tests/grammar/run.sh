#!/bin/sh
# Grammar conformance tests (docs/grammar-conformance-plan.md).
#   ok_*.sc    --parse-only must exit 0; if ok_*.dump exists, --dump must print exactly it.
#   err_*.sc   first line "// expect: E1xx line N"; --parse-only must exit 1 with
#              "FILE:N: syntax error[E1xx]" on stderr.
#   unsup_*.sc first line "// expect: E499 line N"; --check must exit 1 with
#              "FILE:N: error[E499]" on stderr.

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

# expect FILE: sets code and n from the first line, or returns 1.
expect() {
    IFS= read -r first <"$1"
    case $first in
        "// expect: "*) rest=${first#"// expect: "} ;;
        *) return 1 ;;
    esac
    code=${rest%% line *}
    n=${rest##* line }
    case $code in E[0-9][0-9][0-9]) ;; *) return 1 ;; esac
    case $n in ''|*[!0-9]*) return 1 ;; esac
    return 0
}

for f in "$here"/ok_*.sc; do
    [ -e "$f" ] || continue
    name=$(basename "$f")
    if ! "$safec" --parse-only "$f" >"$tmp/out" 2>"$tmp/err" || [ -s "$tmp/out" ]; then
        report_bad "$name" "--parse-only: expected exit 0 and no output: $(cat "$tmp/err")"
        continue
    fi
    gold=${f%.sc}.dump
    if [ -f "$gold" ]; then
        "$safec" --dump "$f" >"$tmp/out" 2>"$tmp/err"
        if ! cmp -s "$tmp/out" "$gold"; then
            report_bad "$name" "--dump differs from $(basename "$gold")"
            continue
        fi
    fi
    report_ok "$name"
done

for f in "$here"/err_*.sc; do
    [ -e "$f" ] || continue
    name=$(basename "$f")
    expect "$f" || { report_bad "$name" "first line must be '// expect: E1xx line N'"; continue; }
    rc=0
    "$safec" --parse-only "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    msg=$(cat "$tmp/err")
    case $msg in
        *":$n: syntax error[$code]"*) ok=1 ;;
        *) ok=0 ;;
    esac
    if [ "$rc" -eq 1 ] && [ "$ok" -eq 1 ]; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 1 and $code at line $n, got exit $rc: $msg"
    fi
done

for f in "$here"/unsup_*.sc; do
    [ -e "$f" ] || continue
    name=$(basename "$f")
    expect "$f" || { report_bad "$name" "first line must be '// expect: E499 line N'"; continue; }
    rc=0
    "$safec" --check "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    msg=$(cat "$tmp/err")
    case $msg in
        *":$n: error[$code]"*) ok=1 ;;
        *) ok=0 ;;
    esac
    cnt=$(grep -c 'error\[' "$tmp/err")
    if [ "$rc" -eq 1 ] && [ "$ok" -eq 1 ] && [ "$cnt" -eq 1 ]; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 1 and one $code at line $n, got exit $rc: $msg"
    fi
done

echo "grammar tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
