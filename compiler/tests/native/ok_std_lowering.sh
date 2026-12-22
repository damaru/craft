#!/bin/sh
# p12 / ISS-692: lowering fixes exposed by std/error and std/encoding.
#   - lifetime parameters are not C parameters (`fn id(a: lifetime, ...)`)
#   - inherent methods are named by their mangled method name and found
#     across a unit boundary (`t.label()` on an imported type)
#   - a temporary receiver borrows through a C99 compound literal
#     (`lib.make_thing(5).label()`)
#   - `match` in value position in a method body
#   - writes through an exclusive slice parameter (`dst[i] = v`)
#   - `str.from_bytes` on an array and a slice view
#   - a non-generic prelude ADT (`Cancelled`) gets its definition on demand
#   - `Option(i32)` instantiated in two units is emitted once in the header
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_std_lowering)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_std_lowering: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_std_lowering: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/lib.craft" <<'SC'
pub struct Thing { pub n: i32 }

pub fn Thing.label(a: lifetime, self: ref(a, Thing)) -> str(a) {
    return match self.n {
        0 => { "zero" }
        _ => { "other" }
    };
}

pub fn id(a: lifetime, x: ref(a, i32)) -> ref(a, i32) {
    return x;
}

pub fn make_thing(n: i32) -> Thing {
    return Thing { n: n };
}

pub fn opt(x: i32) -> Option(i32) {
    return Option.Some(x);
}
SC

cat >"$TMP/main.craft" <<'SC'
use lib = include("lib.craft");
use c = cinclude("string.h");

fn put(dst: ^[]u8, i: usize, v: u8) -> void {
    dst[i] = v;
}

fn pair() -> Option(i32) {
    return lib.opt(7);
}

fn main() -> i32 {
    var n: i32 = 7;
    const r: ref(_, i32) = lib.id(&n);
    if *r != 7 { return 1; }
    var t: lib.Thing = lib.Thing { n: 0 };
    const s: str = t.label();
    if unsafe { c.strcmp(s, "zero") } != 0 { return 2; }
    const s2: str = lib.make_thing(5).label();
    if unsafe { c.strcmp(s2, "other") } != 0 { return 3; }
    var b: [4]u8 = [65, 66, 67, 68];
    put(^b[..], 1, 90);
    if b[1] != 90 { return 4; }
    const v: str = str.from_bytes(b[0..2]);
    if v.len != 2 { return 5; }
    const k: Cancelled = Cancelled {};
    if sizeof(Cancelled) != 1 { return 6; }
    match lib.opt(42) {
        Some(x) => { if x != 42 { return 7; } }
        None => { return 8; }
    }
    match pair() {
        Some(x) => { if x != 7 { return 9; } }
        None => { return 10; }
    }
    const t3: lib.Thing = lib.Thing { n: 3 };
    if t3.label().len != 5 { return 11; }
    return 0;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/main.craft" -o "$TMP/prog" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi

if grep -q 'E600-slice' "$TMP/build"/*.c "$TMP/build"/*.h 2>/dev/null; then
    bad "the emitted C carries an E600-slice marker"
else
    pass "the emitted C carries no E600-slice marker"
fi
if [ "$(grep -c 'typedef struct sc_T6Result\|typedef struct sc_T6Result' "$TMP/build/main.h" 2>/dev/null || true)" -eq 0 ]; then
    pass "the shared header has no duplicate Option/Result typedef"
else
    bad "the shared header repeats a generic occurrence"
fi

rc=0
sc_cmd 30 "$TMP/prog" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "program exits 0"
else
    bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
fi

exit "$fail"
