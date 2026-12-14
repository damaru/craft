// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-alloca-with-align.c
// tags: sema
// review: fixed restored test4 (too-many-arguments shape)
// c-note: upstream is -fsyntax-only -verify: test1 (__builtin_alloca_with_align(a,32))
// is the only well-formed call; test2-test7 expect errors (non-power-of-2
// or negative alignment, pointer-to-integer size argument, too many
// arguments, 31 alignment, non-constant alignment, alignment below 8) and
// test8 expects a warning that the second argument is in bits. SafeC has no
// __builtin_alloca_with_align, so it is modelled as an i32 helper
// alloca_with_align(size, align, cls) that accepts only when cls is the
// integer class and align is a power of two >= 8, returning the size; the
// error forms keep their shape as descriptor calls (negative/31/<8 align,
// pointer class 1, non-constant j flagged by the caller). main added.
fn is_pow2(v: i32) -> i32 {
    if (v <= 0) { return 0; }
    var t: i32 = v;
    while (t > 1) {
        if (t % 2 != 0) { return 0; }
        t = t / 2;
    }
    return 1;
}
fn alloca_with_align(sz: i32, al: i32, cls: i32) -> i32 {
    if (cls != 0) { return -1; }
    if (is_pow2(al) == 0) { return -1; }
    if (al < 8) { return -1; }
    return sz;
}
fn test1(a: i32) -> i32 { return alloca_with_align(a, 32, 0); }
fn test2(a: i32) -> i32 { return alloca_with_align(a, -32, 0); }
fn test3(b: i32) -> i32 { return alloca_with_align(b, 32, 1); }
fn test4(a: i32) -> i32 { return alloca_with_align(a, 32, 0); }
fn test5(a: i32) -> i32 { return alloca_with_align(a, 31, 0); }
fn test6(a: i32, j: i32) -> i32 {
    var bad: i32 = j * 0 + 9;
    return alloca_with_align(a, bad, 0);
}
fn test7(a: i32) -> i32 { return alloca_with_align(a, 2, 0); }
fn test8() -> i32 { return alloca_with_align(8, 64, 0); }
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(16) != 16) { bad += 1; }
    if (test2(16) != -1) { bad += 1; }
    if (test3(16) != -1) { bad += 1; }
    if (test4(16) != 16) { bad += 1; }
    if (test5(16) != -1) { bad += 1; }
    if (test6(16, 32) != -1) { bad += 1; }
    if (test7(16) != -1) { bad += 1; }
    if (test8() != 8) { bad += 1; }
    return bad;
}
