#!/bin/sh
# Incremental build regression: a second build with the same --out-dir must
# keep the cached units' capability summaries so the math archive is linked.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-build-incremental.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

run() {
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@"
    else
        "$@"
    fi
}

cat >"$TMP/main.craft" <<'SC'
use math = include(std/math.craft);

fn main() -> i32 {
    if math.sqrt(9.0) != 3.0 { return 1; }
    if math.fabs(math.cbrt(27.0) - 3.0) > 1e-12 { return 2; }
    return 0;
}
SC

for pass in 1 2; do
    mkdir -p "$TMP/out" "$TMP/sci"
    (cd "$TMP" && run "$CRAFT" build --target linux-x86_64 \
        --out-dir "$TMP/out" --sci-dir "$TMP/sci" \
        main.craft -o "$TMP/prog")
    run "$TMP/prog" || {
        echo "incremental build pass $pass: program failed" >&2
        exit 1
    }
done

# Editing an imported source must update its object and the linked binary on
# the next build without deleting build/ or the .sci files.
cat >"$TMP/dep.craft" <<'SC'
pub fn value() -> i32 { return 1; }
SC
cat >"$TMP/main2.craft" <<'SC'
use dep = include("dep.craft");
fn main() -> i32 { return dep.value(); }
SC
run_build2() {
    (cd "$TMP" && run "$CRAFT" build --target linux-x86_64 \
        --out-dir "$TMP/out" --sci-dir "$TMP/sci" \
        main2.craft -o "$TMP/prog2")
}
run_build2
set +e
run "$TMP/prog2"
st=$?
set -e
if [ "$st" != 1 ]; then
    echo "incremental source edit: first run exit $st, wanted 1" >&2
    exit 1
fi
cat >"$TMP/dep.craft" <<'SC'
pub fn value() -> i32 { return 2; }
SC
run_build2
set +e
run "$TMP/prog2"
st=$?
set -e
if [ "$st" != 2 ]; then
    echo "incremental source edit: second run exit $st, wanted 2 (stale build)" >&2
    exit 1
fi
exit 0
