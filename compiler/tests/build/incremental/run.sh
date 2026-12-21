#!/bin/sh
# Incremental build regression: a second build with the same --out-dir must
# keep the cached units' capability summaries so the math archive is linked.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
SAFEC=${SAFEC:-$ROOT/build/safec}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-build-incremental.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

run() {
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@"
    else
        "$@"
    fi
}

cat >"$TMP/main.sc" <<'SC'
use math = include(std/math.sc);

fn main() -> i32 {
    if math.sqrt(9.0) != 3.0 { return 1; }
    if math.cbrt(27.0) != 3.0 { return 2; }
    return 0;
}
SC

for pass in 1 2; do
    mkdir -p "$TMP/out" "$TMP/sci"
    (cd "$TMP" && run "$SAFEC" build --target linux-x86_64 \
        --out-dir "$TMP/out" --sci-dir "$TMP/sci" \
        main.sc -o "$TMP/prog")
    run "$TMP/prog" || {
        echo "incremental build pass $pass: program failed" >&2
        exit 1
    }
done
exit 0
