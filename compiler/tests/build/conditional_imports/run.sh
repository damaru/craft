#!/bin/sh
# Conditional imports: the selected branch's module is built and linked, and a
# missing module/header in the untaken branch is never resolved.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-condimport.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

run() {
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@"
    else
        "$@"
    fi
}

cat >"$TMP/impl64.craft" <<'SC'
pub fn value() -> i32 { return 40; }
SC
cat >"$TMP/main.craft" <<'SC'
use target = include(std/target.craft);

when (target.PTR_BITS == 64) {
    use impl = include(./impl64.craft);
    const suffix: i32 = 2;
} else {
    use impl = include(./missing32.craft);
    const suffix: i32 = 0;
}

fn main() -> i32 { return impl.value() + suffix - 42; }
SC

mkdir -p "$TMP/out" "$TMP/sci"
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 \
    --out-dir "$TMP/out" --sci-dir "$TMP/sci" main.craft -o "$TMP/prog" \
    >"$TMP/build.err" 2>&1)
run "$TMP/prog"
if [ ! -f "$TMP/out/impl64.o" ]; then
    echo "selected conditional module object was not built" >&2
    exit 1
fi
if [ -e "$TMP/out/missing32.o" ]; then
    echo "untaken conditional module was built" >&2
    exit 1
fi

# An imported unit may itself select an import conditionally.
cat >"$TMP/dep.craft" <<'SC'
pub fn value() -> i32 { return 7; }
SC
cat >"$TMP/lib.craft" <<'SC'
use target = include(std/target.craft);
when (target.PTR_BITS == 64) {
    use dep = include(./dep.craft);
} else {
    use dep = include(./missing_dep.craft);
}
pub fn get() -> i32 { return dep.value(); }
SC
cat >"$TMP/main2.craft" <<'SC'
use lib = include(./lib.craft);
fn main() -> i32 { return lib.get() - 7; }
SC
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 \
    --out-dir "$TMP/out2" --sci-dir "$TMP/sci" main2.craft -o "$TMP/prog2" \
    >"$TMP/build2.err" 2>&1)
run "$TMP/prog2"
if [ ! -f "$TMP/out2/dep.o" ]; then
    echo "conditional import inside imported unit was not built" >&2
    exit 1
fi
exit 0
