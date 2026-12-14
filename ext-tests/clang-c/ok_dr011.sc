// source: refs/rust/src/llvm-project/clang/test/C/drs/dr011.c
// tags: dr c89 c99 c11 c17 c2x
// review: fixed E401 migration: 3 reads of var globals `i`/`j` wrapped in the statement form `unsafe { ... }` (ISS-186: a `const` array global is not lowerable)
// c-note: upstream is FileCheck-only (no diagnostics): `int i[10];` and
// `int j[];` merge to globals [10 x i32] and [1 x i32] zeroinitializer
// (incomplete-array tentative definition assumed one element). SafeC
// arrays need a size, so j becomes [1]i32 (implicit-order/shape kept) and
// i stays [10]i32; both zero-filled. Item-level array globals of i32 lower
// as `var` (unlike item-level str globals, which fail); they cannot be
// `const` because a const array initialiser is not lowerable (ISS-186), so
// they stay mutable and every read sits in `unsafe { ... }` (E401).
// main added (C has none).
var i: [10]i32 = [0, ..];
var j: [1]i32 = [0];

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (i[0] != 0) { bad += 1; } }
    unsafe { if (i[9] != 0) { bad += 1; } }
    unsafe { if (j[0] != 0) { bad += 1; } }
    return bad;
}
