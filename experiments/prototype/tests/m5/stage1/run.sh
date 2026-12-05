#!/bin/sh
# M5 E3: the ten Stage 1 cases (tests/stage1) through the obligation engine, compared with
# src/borrowck.c on the originals. Pass: for every case, the engine's accept/reject verdict and
# its error codes equal borrowck's exactly, and the translated expect header equals both.
# The original tests/stage1 header is reported as a note when it differs (it is incomplete).
# Prints the comparison table.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
repo=$(cd "$root/../borrowck" && pwd)
safec=${SAFEC:-$root/build/safec}
orig=$repo/tests/stage1
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0
fail=0

if ! cc -std=c11 -O1 -o "$tmp/borrowck" "$repo/src/borrowck.c"; then
    echo "FAIL cannot build src/borrowck.c"
    exit 1
fi

# verdict FILE RC: "ok", or the sorted distinct error codes, or "input" for exit 2
# Only exit 0 (ok), 1 (error codes) and 2 (input error) are verdicts. Any other status, such as
# a crash (134, 139) or a sanitizer abort, is reported as crash:N so it can never equal a
# checker's verdict (review finding: a crashing engine that printed E002 used to pass).
verdict() {
    case $2 in
        0) echo ok ;;
        1) grep -o 'error\[E[0-9]*\]' "$1" | sed 's/error\[//; s/\]//' | sort -u | paste -sd, - ;;
        2) echo input ;;
        *) echo "crash:$2" ;;
    esac
}

printf '%-30s %-10s %-10s %-10s %s\n' case expected borrowck engine verdict
for f in "$here"/*.sc; do
    name=$(basename "$f")
    case $name in ok_* | err_*) ;; *) continue ;; esac
    exp=$(sed -n '1s#^// expect: ##p' "$f")
    base=$(sed -n '1s#^// expect: ##p' "$orig/$name")
    [ -z "$base" ] && base=ok
    rc=0
    "$tmp/borrowck" "$orig/$name" >"$tmp/bo" 2>"$tmp/be" || rc=$?
    bc=$(verdict "$tmp/be" "$rc")
    rc=0
    "$safec" --check-obligations "$f" >"$tmp/eo" 2>"$tmp/ee" || rc=$?
    en=$(verdict "$tmp/ee" "$rc")
    note=""
    [ "$base" != "$bc" ] && note=" (original header $base is incomplete)"
    if [ "$bc" = "$en" ] && [ "$exp" = "$en" ]; then
        verdict_txt=PASS
        pass=$((pass + 1))
    else
        verdict_txt=FAIL
        fail=$((fail + 1))
    fi
    printf '%-30s %-10s %-10s %-10s %s%s\n' "${name%.sc}" "$exp" "$bc" "$en" "$verdict_txt" "$note"
done

echo "E3 engine vs borrowck: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
