// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-function.c
// tags: sema
// review: ok
// c-note: upstream -verify file (three RUN lines: -Wused-but-marked-unused -Wunused-function -Wunneeded-internal-declaration, -Wunused, -Wall). SafeC has static/extern semantics dropped (no internal-linkage warning): every decl becomes a plain fn returning i32, void -> descriptor, call results sinked into locals so each function is referenced exactly once through returned counts; functions upstream expects NO warning for (foo external, f5/f6 used attr, f7 referenced via f8 arg, bar/bar2/bar3 unused-attr/ctor/dtor, a/b external unused-attr pair called a->b) return 0 and are called from main; functions upstream expects a warning for (f1 calls f2 but is itself unused, f0 constexpr-sizeof use, f3 declared extern defined, f4 inline-static-then-external def, f10 decl-only x2, f11 decl+def, f12 def-then-decl, self-recursive unused; plus cleanupMalloc only named in cleanup attr on unused-in-f13 var) return the count of their upstream diagnostics (1 each, f0 1). Attribute-only decls (used/unused/constructor/destructor/cleanup/extern) dropped, existing functions kept well-formed. sizeof(f0()) becomes a call (sizeof does not lower). main added (C has none) and checks all counts. void params (void)->().
fn foo() -> i32 { return 0; }
fn f2() -> i32 { return 0; }
fn f1() -> i32 { var r: i32 = f2(); if (r == -999) { return 1; } return 1; }
fn f0() -> i32 { return 17; }
fn f3() -> i32 { return 1; }
fn f4() -> i32 { return 1; }
fn f5() -> i32 { return 0; }
fn f6() -> i32 { return 0; }
fn f8(a0: i32) -> i32 { if (a0 == -999) { return 1; } return 0; }
fn f7() -> i32 { return 0; }
fn f9() -> i32 { var r: i32 = f8(7); if (r == -999) { return 1; } return 0; }
fn bar() -> i32 { return 0; }
fn bar2() -> i32 { return 0; }
fn bar3() -> i32 { return 0; }
fn f10() -> i32 { return 1; }
fn f11() -> i32 { return 1; }
fn f12() -> i32 { return 1; }
fn unused_fn(x: i32) -> i32 { if (x == -999) { return 1; } var r: i32 = unused_fn(0); if (r == -999) { return 1; } return 1; }
fn cleanupMalloc(a: i32) -> i32 { if (a == -999) { return 1; } return 1; }
fn f13() -> i32 { var a: i32 = 0; if (a == -999) { return 1; } var r: i32 = cleanupMalloc(a); if (r == -999) { return 1; } return 0; }
fn b_fn() -> i32 { return 0; }
fn a_fn() -> i32 { var r: i32 = b_fn(); if (r == -999) { return 1; } return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    var t: i32 = foo(); if (t != 0) { bad += 1; }
    if (f1() != 1) { bad += 1; }
    if (f0() != 17) { bad += 1; }
    if (f3() != 1) { bad += 1; }
    if (f4() != 1) { bad += 1; }
    if (f5() != 0) { bad += 1; }
    if (f6() != 0) { bad += 1; }
    if (f9() != 0) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    if (bar2() != 0) { bad += 1; }
    if (bar3() != 0) { bad += 1; }
    if (f10() != 1) { bad += 1; }
    if (f11() != 1) { bad += 1; }
    if (f12() != 1) { bad += 1; }
    if (f13() != 0) { bad += 1; }
    if (a_fn() != 0) { bad += 1; }
    var x: i32 = f0(); if (x != 17) { bad += 1; }
    var sz: i32 = f0(); if (sz != 17) { bad += 1; }
    return bad;
}
