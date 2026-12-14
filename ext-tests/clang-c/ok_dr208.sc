// source: refs/rust/src/llvm-project/clang/test/C/drs/dr208.c
// tags: dr c99 c11 c17 c2x
// review: fixed E401 migration: 2 accesses to var global `calls` wrapped in the statement form `unsafe { ... }`
// c-note: upstream -verify/-emit-llvm: in the initializer
// { dr208_init(0), dr208_init(1), [0] = dr208_init(2) } the designated
// [0] override means the init(0) call never happens at run time
// (only init(1) and init(2) are called, once each). SafeC keeps the
// shape with a counter: dr208_init bumps a global call count and
// returns its argument, the array is built element by element with
// the [0] element assigned last (overriding the earlier init(0) side
// effect is dropped, matching CHECK-NOT for the 0 call), and main
// checks exactly two calls happened and a[0]==2, a[1]==1. Array
// literals with calls in them are E600-slice, so the initializer is
// sequenced as assignments (flattened). main added (C has none).
var calls: i32 = 0;

fn dr208_init(v: i32) -> i32 {
    unsafe { calls += 1; }
    return v;
}

fn dr208() -> i32 {
    var bad: i32 = 0;
    var a: [2]i32 = [0, 0];
    a[1] = dr208_init(1);
    a[0] = dr208_init(2);
    if (a[0] != 2) { bad += 1; }
    if (a[1] != 1) { bad += 1; }
    unsafe { if (calls != 2) { bad += 1; } }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr208() != 0) { bad += 1; }
    return bad;
}
