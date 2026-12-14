// source: refs/rust/src/llvm-project/clang/test/Sema/block-args.c
// tags: sema blocks
// review: fixed restored test4, test5_helper, test5 and test6
// c-note: SafeC has no Clang blocks: block literals ^(...) {...} become plain named fns, block-pointer params (void*) become integer sink params (ptr-to-void param calling does not lower; take is a prelude name in SafeC so renamed take_blk, and `test` is reserved so the C test() fn is renamed test_blk), and immediate block calls become plain calls. Upstream expected-errors (duplicate param x, too many args to block call, missing type specifier in ^((x))) are made well formed: duplicate renamed, excess-arg calls dropped to declared arity keeping shape, ^((x)) becomes ^(int x). Unnamed params in f0 become named (omitted-name warning is diagnostic only). Array param int array[n] in test5 becomes i32 param (array params not lowered); array_ty block param in test6 becomes i32 scalar. Assigning to a param is E003 in SafeC, so block body uses a local copy and returns it. main added (C main has no return); test_blk returns the last block result (5). test4
// (the ^((x)) block, upstream an expected-error) becomes blk_test4 assigned to a
// fn-pointer local, test5_helper/test5 keep the block-taking helper and its call,
// and test6 keeps the array_ty block-pointer call.
fn take_blk(v: i32) -> i32 { return v; }
fn blk_x(x: i32) -> i32 { return x + 1; }
fn blk_xx(x: i32) -> i32 { return x * x; }
fn blk_ret1() -> i32 { return 1; }
fn blk_ret2(x: i32) -> i32 { return 2; }
fn blk_ret5(p: i32, q: i32) -> i32 { return 5; }
fn blk_argcount(c: i32) -> i32 { var argCount: i32 = c; argCount = 3; return argCount; }
fn blk_f0_dummy(p: i32, d: f64, c: i32) -> i32 { return p; }
fn blk_test5(n: i32, arr: i32) -> i32 { return n; }
fn blk_test6(arr: i32) -> i32 { return arr; }
fn blk_test4(x: i32) -> i32 { return x; }
fn test4() -> i32 {
    var f: (i32) -> i32 = blk_test4;
    return f(7);
}
fn test5_helper(b: (i32, i32) -> i32) -> i32 { return b(1, 0); }
fn test5() -> i32 { return test5_helper(blk_test5); }
fn test6() -> i32 {
    var block: (i32) -> i32 = blk_test6;
    var arr: i32 = 0;
    return block(arr);
}
fn test_blk() -> i32 {
    var s: i32 = 0;
    s = take_blk(0);
    s = take_blk(blk_x(0));
    var cp: (i32) -> i32 = blk_xx;
    s = take_blk(0);
    var arg: i32 = 0;
    s = blk_ret1();
    s = blk_ret2(arg);
    s = blk_ret5(arg, arg);
    if (cp(2) != 4) { return 9; }
    return s;
}
fn f0() -> i32 { return blk_f0_dummy(1, 1.34, 97); }
fn main() -> i32 {
    var argc: i32 = 0;
    var r: i32 = blk_argcount(argc);
    if (test_blk() != 5) { return 1; }
    if (r != 3) { return 2; }
    if (blk_xx(4) != 16) { return 3; }
    if (test4() != 7) { return 4; }
    if (test5() != 1) { return 5; }
    if (test6() != 0) { return 6; }
    return 0;
}
