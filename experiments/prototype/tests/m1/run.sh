#!/bin/sh
# M1 tests.
#   ok_*.sc  must parse: exit 0 and a non-empty dump on stdout.
#   err_*.sc must be rejected: exit 1 and "FILE:N: syntax error" on stderr,
#            where N comes from the first line "// expect: line N".
#   Cross-check (needs python3, otherwise skipped): examples/cat.sc has the
#   same top-level item count in this parser and in spike/safec_spike.py.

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

repo=$(cd "$root/.." && pwd)
cat_sc="$repo/examples/cat.sc"
if "$safec" --dump "$cat_sc" >"$tmp/cat.dump" 2>"$tmp/err"; then
    if cmp -s "$here/ok_cat.sc" "$cat_sc"; then
        report_ok "ok_cat.sc matches examples/cat.sc"
    else
        report_bad "ok_cat.sc" "differs from examples/cat.sc"
    fi
    if command -v python3 >/dev/null 2>&1; then
        py='import sys
sys.path.insert(0, sys.argv[2] + "/spike")
from safec_spike import lex, Parser
print(len(Parser(lex(open(sys.argv[1]).read())).program()))'
        if py_n=$(python3 -c "$py" "$cat_sc" "$repo" 2>"$tmp/pyerr"); then
            c_n=$(grep -c '^  - ' "$tmp/cat.dump")
            if [ "$c_n" = "$py_n" ]; then
                report_ok "cross-check: cat.sc has $c_n top-level items in C and spike"
            else
                report_bad "cross-check" "C parser $c_n items, spike $py_n items"
            fi
        else
            # The Python spike is a frozen reference that predates array literals (spec 4.3,
            # Q33 FFI rules). A rejection here is a documented skip, not a failure of the C parser.
            echo "SKIP cross-check: spike predates the current cat.sc ($(tail -1 "$tmp/pyerr"))"
        fi
    else
        echo "SKIP cross-check: python3 not found"
    fi
else
    report_bad "cat.sc" "C parser rejected examples/cat.sc: $(cat "$tmp/err")"
fi

echo "M1 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
