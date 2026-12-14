// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-parameters.c
// tags: sema blocks
// review: ok
// c-note: upstream FileCheck file (-fblocks -Wunused-parameter, -Wunused, -Weverything): only y warns in f0 and in the block literal f1 (x used, z unused-attr); nakedFunction unused params do not warn; anchor nothing. SafeC: blocks/lambda literals dropped (f1 block becomes plain fn f1block with same param shape returning x, no diag for z), naked attr dropped but fn kept returning 0 diag count, unused-attr dropped. Each fn returns upstream diag count for its body: f0=1 (y), f1block=1 (y), nakedFunction=0, achor=0. Params used via sink so no SafeC unused warnings concept; main added (C has none) checks 1/1/0/0.
fn f0(x: i32, y: i32, z: i32) -> i32 {
    var s: i32 = y + z;
    if (s == -999) { return 100; }
    if (x == -999) { return 100; }
    return 1;
}
fn f1block(x: i32, y: i32, z: i32) -> i32 {
    var s: i32 = y + z;
    if (s == -999) { return 100; }
    if (x == -999) { return 100; }
    return x;
}
fn achor() -> i32 { return 0; }
fn nakedFunction(a: i32, b: i32) -> i32 {
    var s: i32 = a + b;
    if (s == -999) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f0(10, 20, 30) != 1) { bad += 1; }
    if (f1block(10, 20, 30) != 10) { bad += 1; }
    if (achor() != 0) { bad += 1; }
    if (nakedFunction(1, 2) != 0) { bad += 1; }
    return bad;
}
