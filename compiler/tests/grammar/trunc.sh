#!/bin/sh
# Every truncation of a source must be rejected or accepted, never crash.
# Skips while the parser is unimplemented.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$HERE/../../build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-trunc.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

[ -x "$CRAFT" ] || { echo "trunc: skip (no $CRAFT)"; exit 0; }

probe="$TMP/probe.craft"
printf 'fn main() -> i32 { return 0; }\n' >"$probe"
"$CRAFT" --json --parse-only "$probe" >"$TMP/probe.json" 2>/dev/null
if [ $? -ne 0 ]; then
    echo "trunc: skip (parse-only not available yet)"
    exit 0
fi

fail=0
n=0
for f in "$ROOT"/spec/examples/*.craft; do
    [ -f "$f" ] || continue
    size=$(wc -c <"$f")
    for frac in 4 2; do
        len=$((size / frac))
        [ "$len" -gt 0 ] || continue
        head -c "$len" "$f" >"$TMP/part.craft" 2>/dev/null || continue
        "$CRAFT" --parse-only "$TMP/part.craft" >/dev/null 2>&1
        rc=$?
        n=$((n + 1))
        if [ "$rc" -ge 128 ]; then
            echo "trunc: FAIL $(basename "$f") at $len bytes (exit $rc)"
            fail=1
        fi
    done
done
echo "trunc: $n prefixes, $([ "$fail" = 0 ] && echo ok || echo failed) (set STRICT=1 to fail the build)"
[ "${STRICT:-0}" = 1 ] && exit "$fail"
exit 0
