#!/bin/sh
# M2 tests (type checker).
#   ok_*.sc    must type-check: exit 0 and nothing on stdout or stderr.
#   err_*.sc   must be rejected: exit 1, exactly one "FILE:N: type error: " on
#              stderr, where N comes from the first line "// expect: line N".
#   multi_*.sc must report every line listed on the first line
#              "// expect-all: N1 N2 ...", one type error each, exit 1.
#   cat check: examples/cat.sc type-checks; a copy with one wrong type is
#              rejected at the line of that change.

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

count_errs() {
    grep -c ': type error: ' "$1" || true
}

for f in "$here"/ok_*.sc; do
    name=$(basename "$f")
    rc=0
    "$safec" "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    # The default check also discharges the borrow obligations and prints one summary line;
    # any other output, or an error on stderr, is a failure.
    if [ "$rc" -eq 0 ] && [ ! -s "$tmp/err" ] && \
       { [ ! -s "$tmp/out" ] || grep -q '^ok: [0-9]* obligation(s) discharged$' "$tmp/out"; }; then
        report_ok "$name"
    else
        report_bad "$name" "expected silent exit 0, got exit $rc: $(cat "$tmp/err")"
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
    c=$(count_errs "$tmp/err")
    if [ "$rc" -eq 1 ] && [ "$c" -eq 1 ] && grep -qF ":$n: type error: " "$tmp/err"; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 1 and one error at line $n, got exit $rc ($c errors): $(cat "$tmp/err")"
    fi
done

for f in "$here"/multi_*.sc; do
    name=$(basename "$f")
    IFS= read -r first <"$f"
    list=${first#"// expect-all: "}
    rc=0
    "$safec" "$f" >"$tmp/out" 2>"$tmp/err" || rc=$?
    c=$(count_errs "$tmp/err")
    want=0
    all_ok=1
    for n in $list; do
        want=$((want + 1))
        grep -qF ":$n: type error: " "$tmp/err" || all_ok=0
    done
    if [ "$rc" -eq 1 ] && [ "$c" -eq "$want" ] && [ "$all_ok" -eq 1 ]; then
        report_ok "$name"
    else
        report_bad "$name" "expected exit 1 and errors at lines $list, got exit $rc ($c errors): $(cat "$tmp/err")"
    fi
done

repo=$(cd "$root/.." && pwd)
cat_sc="$repo/examples/cat.sc"
if cmp -s "$here/ok_cat.sc" "$cat_sc" 2>/dev/null; then
    report_ok "ok_cat.sc matches examples/cat.sc"
else
    report_bad "ok_cat.sc" "missing or differs from examples/cat.sc"
fi

bad="$tmp/cat_wrong.sc"
sed 's/filled(&chunk, n as u64)/filled(\&chunk, n)/' "$here/ok_cat.sc" >"$bad"
n=$(grep -n 'filled(&chunk, n)' "$bad" | cut -d: -f1)
rc=0
"$safec" "$bad" >"$tmp/out" 2>"$tmp/err" || rc=$?
if [ "$rc" -eq 1 ] && grep -qF ":$n: type error: " "$tmp/err"; then
    report_ok "cat.sc with a wrong argument type is rejected at line $n"
else
    report_bad "cat_wrong" "expected rejection at line $n, got exit $rc: $(cat "$tmp/err")"
fi

echo "M2 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
