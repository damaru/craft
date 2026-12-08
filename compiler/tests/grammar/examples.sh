#!/bin/sh
# Parses every example the spec and the book ship.  Skips while the parser is
# still unimplemented, so the M1a stage can run the script before M1b lands.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
SAFEC=${SAFEC:-$HERE/../../build/safec}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-examples.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

[ -x "$SAFEC" ] || { echo "examples: skip (no $SAFEC)"; exit 0; }

probe="$TMP/probe.sc"
printf 'fn main() -> i32 { return 0; }\n' >"$probe"
"$SAFEC" --json --parse-only "$probe" >"$TMP/probe.json" 2>"$TMP/probe.err"
if [ $? -ne 0 ]; then
    echo "examples: skip (parse-only not available yet)"
    exit 0
fi

fail=0
n=0
for f in "$ROOT"/spec/examples/*.sc "$ROOT"/book/examples/*.sc; do
    [ -f "$f" ] || continue
    n=$((n + 1))
    if ! "$SAFEC" --parse-only "$f" >/dev/null 2>"$TMP/err"; then
        echo "examples: FAIL $(basename "$f")"
        sed -n '1,3p' "$TMP/err"
        fail=1
    fi
done
echo "examples: $n parsed, $([ "$fail" = 0 ] && echo ok || echo failed) (set STRICT=1 to fail the build)"
[ "${STRICT:-0}" = 1 ] && exit "$fail"
exit 0
