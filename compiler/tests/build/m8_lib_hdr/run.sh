#!/bin/sh
# M8: end-to-end static/shared library emission (--emit-lib=static|shared)
# and C99/C++ FFI header generation (--emit-header), linked from a C caller.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
CC=${CRAFT_CC:-${CC:-cc}}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m8-lib.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/mylib.craft" <<'EOF'
pub extern "C" fn sc_add(a: i32, b: i32) -> i32 {
    return a + b;
}
EOF

cat >"$TMP/caller.c" <<'EOF'
#include "mylib.h"
#include <stdio.h>

int main(void) {
    int32_t r = sc_add(19, 23);
    printf("r=%d\n", (int)r);
    return r == 42 ? 0 : 1;
}
EOF

mkdir -p "$TMP/sci" "$TMP/out" "$TMP/out_so"

# 1. Build static library + FFI header
(cd "$TMP" && "$CRAFT" build --emit-lib=static --emit-header="$TMP/mylib.h" \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out" -o "$TMP/libmylib.a" mylib.craft)
[ -f "$TMP/libmylib.a" ] || { echo "missing libmylib.a" >&2; exit 1; }
[ -f "$TMP/mylib.h" ] || { echo "missing mylib.h" >&2; exit 1; }
grep -q 'sc_add' "$TMP/mylib.h" || { echo "sc_add missing from mylib.h" >&2; exit 1; }

# Link C caller against static library
"$CC" -std=c99 -Wall -Wextra -Werror -I "$TMP" "$TMP/caller.c" "$TMP/libmylib.a" -o "$TMP/call_static"
out1=$("$TMP/call_static")
[ "$out1" = "r=42" ] || { echo "static: expected r=42, got $out1" >&2; exit 1; }

# 2. Build shared library
(cd "$TMP" && "$CRAFT" build --emit-lib=shared \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out_so" -o "$TMP/libmylib.so" mylib.craft)
[ -f "$TMP/libmylib.so" ] || { echo "missing libmylib.so" >&2; exit 1; }

# Link C caller against shared library
"$CC" -std=c99 -Wall -Wextra -Werror -I "$TMP" "$TMP/caller.c" "$TMP/libmylib.so" \
    "-Wl,-rpath,$TMP" -o "$TMP/call_shared"
out2=$("$TMP/call_shared")
[ "$out2" = "r=42" ] || { echo "shared: expected r=42, got $out2" >&2; exit 1; }

exit 0
