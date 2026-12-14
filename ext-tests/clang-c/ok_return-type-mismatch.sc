// source: refs/rust/src/llvm-project/clang/test/Sema/return-type-mismatch.c
// tags: sema
// review: ok
// c-note: upstream two -verify runs expect return-mismatch/return-type
// warnings: test1 `void test1(void){return 1;}`, test2 `int test2(void)
// {return;}`, test3/test8 non-void falling off end, test4 non-void not
// returning in all paths (calls noreturn foo() via ||). SafeC forbids a
// value in a void fn and requires a value in an i32 fn, and an ok_ file
// must check and run, so every fn is made well formed keeping its shape:
// test1's `return 1;` becomes bare `return;`, test2/test3/test8 gain a
// sentinel `return 0;`, test4 gains a trailing `return 0;` after its
// `(bar() || foo())` expression. test5/test6 already well formed, kept.
// Declarations foo (noreturn attr, cb style ignored, called in test4),
// bar, test7 (bare foo() then sentinel) kept as plain fns; the noreturn
// attribute is dropped (test4's call is sequenced before the sentinel,
// never relied on to diverge). main added (C test has none); it calls
// every fn and checks sentinels are 0.
fn foo() -> i32 { return 0; }
fn bar() -> i32 { return 0; }

fn test1() -> void {
    return;
}

fn test2() -> i32 {
    return 0;
}

fn test3() -> i32 {
    return 0;
}

fn test4() -> i32 {
    var v: i32 = 0;
    if (bar() == 0) { v = 1; }
    if (v == 1) { foo(); }
    return 0;
}

fn test5() -> void {
}

fn test6() -> i32 {
    return 0;
}

fn test7() -> i32 {
    foo();
    return 0;
}

fn test8() -> i32 {
    bar();
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    test1();
    if (test2() != 0) { bad += 1; }
    if (test3() != 0) { bad += 1; }
    if (test4() != 0) { bad += 1; }
    test5();
    if (test6() != 0) { bad += 1; }
    if (test7() != 0) { bad += 1; }
    if (test8() != 0) { bad += 1; }
    return bad;
}
