#!/bin/sh
# M10c: end-to-end build, link, and run of pragma(dynamic) list[...] / map{...}
# lowered to libsc_dyn.a calls with --strict-c.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
CRAFT_CC=${CRAFT_CC:-${CC:-cc}}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m10-e2e.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/chk.c" <<'EOF'
#include <stdint.h>
#include "craft_dyn.h"

size_t dyn_chk_list_len(int64_t l) {
    return sc_dyn_list_len((const sc_dyn_list_t *)(uintptr_t)l);
}
size_t dyn_chk_map_len(int64_t m) {
    return sc_dyn_map_len((const sc_dyn_map_t *)(uintptr_t)m);
}
int dyn_chk_map_has_a(int64_t m) {
    return sc_dyn_map_has((const sc_dyn_map_t *)(uintptr_t)m, "a", 1);
}
int dyn_chk_map_has_d(int64_t m) {
    return sc_dyn_map_has((const sc_dyn_map_t *)(uintptr_t)m, "d", 1);
}
int dyn_chk_map_has_z(int64_t m) {
    return sc_dyn_map_has((const sc_dyn_map_t *)(uintptr_t)m, "z", 1);
}
int64_t dyn_chk_map_b(int64_t m) {
    return sc_dyn_as_int(sc_dyn_map_get((const sc_dyn_map_t *)(uintptr_t)m, "b", 1));
}
int64_t dyn_chk_list_2(int64_t l) {
    return sc_dyn_as_int(sc_dyn_list_get((const sc_dyn_list_t *)(uintptr_t)l, 2));
}
int dyn_chk_ops(int64_t a, int64_t b) {
    sc_dyn da = sc_dyn_from_int(a);
    sc_dyn db = sc_dyn_from_int(b);
    sc_dyn sum = sc_dyn_add(da, db);
    sc_dyn diff = sc_dyn_sub(da, db);
    sc_dyn prod = sc_dyn_mul(da, db);
    sc_dyn neg = sc_dyn_neg(db);
    if (sc_dyn_as_int(sum) != a + b) return 0;
    if (sc_dyn_as_int(diff) != a - b) return 0;
    if (sc_dyn_as_int(prod) != a * b) return 0;
    if (sc_dyn_as_int(neg) != -b) return 0;
    if (!sc_dyn_deep_eq(sum, sc_dyn_from_int(a + b))) return 0;
    if (!sc_dyn_lt(db, da)) return 0;
    if (!sc_dyn_le(db, db)) return 0;
    return 1;
}
EOF

cat >"$TMP/dyn_app.craft" <<'EOF'
pragma(dynamic);

use io = cinclude("stdio.h");

extern "C" {
    fn dyn_chk_list_len(l: i64) -> usize;
    fn dyn_chk_map_len(m: i64) -> usize;
    fn dyn_chk_map_has_a(m: i64) -> c_int;
    fn dyn_chk_map_has_d(m: i64) -> c_int;
    fn dyn_chk_map_has_z(m: i64) -> c_int;
    fn dyn_chk_map_b(m: i64) -> i64;
    fn dyn_chk_list_2(l: i64) -> i64;
    fn dyn_chk_ops(a: i64, b: i64) -> c_int;
}

fn make_list(x: i32) -> i64 {
    return list[1, 2, x];
}

fn make_map(xs: i64) -> i64 {
    return map{ "a": xs, "b": 42, "c": true, "d": "hello" };
}

fn main() -> i32 {
    const xs: i64 = make_list(3);
    const m: i64 = make_map(xs);
    var ll: usize = 0;
    var ml: usize = 0;
    var ha: c_int = 0;
    var hd: c_int = 0;
    var hz: c_int = 0;
    var b: i64 = 0;
    var e2: i64 = 0;
    var ops: c_int = 0;
    unsafe {
        ll = dyn_chk_list_len(xs);
        ml = dyn_chk_map_len(m);
        ha = dyn_chk_map_has_a(m);
        hd = dyn_chk_map_has_d(m);
        hz = dyn_chk_map_has_z(m);
        b = dyn_chk_map_b(m);
        e2 = dyn_chk_list_2(xs);
        ops = dyn_chk_ops(10, 3);
        io.printf("list=%zu map=%zu has=%d,%d,%d b=%lld e2=%lld ops=%d\n", ll, ml, ha, hd, hz, b, e2, ops);
    }
    if ll != 3 || ml != 4 || ha != 1 || hd != 1 || hz != 0 || b != 42 || e2 != 3 || ops != 1 {
        return 1;
    }
    return 0;
}
EOF

mkdir -p "$TMP/sci" "$TMP/out"
"$CRAFT_CC" -std=c99 -Wall -Wextra -pedantic -Werror \
    -I"$ROOT/runtime/include" -c "$TMP/chk.c" -o "$TMP/chk.o"
(cd "$TMP" && "$CRAFT" build --strict-c --ld-flag "$TMP/chk.o" --ld-flag "$ROOT/build/rt/libsc_dyn.a" \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out" -o "$TMP/out/dyn_app" dyn_app.craft)
out=$("$TMP/out/dyn_app")
[ "$out" = "list=3 map=4 has=1,1,0 b=42 e2=3 ops=1" ] || {
    echo "expected 'list=3 map=4 has=1,1,0 b=42 e2=3 ops=1', got: $out" >&2
    exit 1
}

exit 0
