// source: refs/rust/src/llvm-project/clang/test/Sema/attr-regparm.c
// tags: sema
// review: ok
// c-note: upstream runs -fsyntax-only -verify on i386: regparm needs one
// integer-constant argument in [0,3]; redeclaring a function with a
// different regparm value errors, and gnu::regparm on a non-function type
// or trailing a declarator warns. SafeC has no regparm attribute, so the
// attribute is dropped everywhere; the valid x0(regparm 2), x5(regparm 3,
// with its matching plain redeclaration) and x6(regparm 3 forms) become
// plain declarations, the invalid-argument x1(1.0)/x2(-1)/x3(5)/x4(5,3)
// become plain zero-arg declarations, and each conflicting redeclaration
// collapses to one definition (x5, x6 kept once). The four x6 spellings in
// C are the same function, so they fold to the single x6. main added; the
// C test is -fsyntax-only with no main.
fn x0() -> i32 { return 2; }
fn x1() -> i32 { return 0; }
fn x2() -> i32 { return 0; }
fn x3() -> i32 { return 0; }
fn x4() -> i32 { return 0; }
fn x5(a: i32) -> void {}
fn x6(a: i32) -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    if (x0() != 2) { bad += 1; }
    if (x1() != 0) { bad += 1; }
    if (x2() != 0) { bad += 1; }
    if (x3() != 0) { bad += 1; }
    if (x4() != 0) { bad += 1; }
    x5(0);
    x6(0);
    return bad;
}
