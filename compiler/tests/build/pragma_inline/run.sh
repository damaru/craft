#!/bin/sh
# pragma(inline) bodies are exported in interfaces and emitted as static inline
# definitions in importing units, including transitive inline callees.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-inline.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

run() {
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@"
    else
        "$@"
    fi
}

cat >"$TMP/leaf.craft" <<'SC'
pragma(inline)
pub fn inc(x: i32) -> i32 { return x + 1; }
SC
cat >"$TMP/mid.craft" <<'SC'
use leaf = include(./leaf.craft);

pragma(inline)
pub fn add1(x: i32) -> i32 { return leaf.inc(x); }
SC
cat >"$TMP/main.craft" <<'SC'
use mid = include(./mid.craft);

fn main() -> i32 { return mid.add1(41) - 42; }
SC

mkdir -p "$TMP/out" "$TMP/sci"
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 --keep-c \
    --out-dir "$TMP/out" --sci-dir "$TMP/sci" main.craft -o "$TMP/prog" \
    >"$TMP/build.err" 2>&1)
run "$TMP/prog"
grep -q 'static inline int32_t .*add1' "$TMP/out/main.c"
grep -q 'static inline int32_t .*inc' "$TMP/out/main.c"
# The caller uses the local inline copy, not an extern declaration of add1.
if grep -q 'extern int32_t .*add1' "$TMP/out/main.c"; then
    echo "importing unit still declares the inline callee extern" >&2
    exit 1
fi
exit 0
