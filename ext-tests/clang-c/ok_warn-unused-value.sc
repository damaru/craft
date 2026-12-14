// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-value.c
// tags: sema c11
// review: fixed pr4806 body so the mutated item globals i/j are touched only in unsafe (E401)
// c-note: upstream -verify (-Wunused-value -Wunused-label, -Wunused, -Wall) 112-line comma/statement-expr/volatile/Generic file. SafeC restructuring: comma ops sequenced (left operand that is a plain var =1 warn, i++/j++ call forms 0, foo()/void-cast 0), GNU statement-expr ({}) dropped as empty probe, goto label -> descriptor flag, ptr deref *pi (warn 1) vs volatile *pj (0) become i32 descriptors (local ptr does not lower), (void)sizeof/Generic/Alignof with side-effect operand (++val/val++) each warn 1 unevaluated probe (sizeof(VLA type) and *(val=1,&arr) and GenTest(val++) are 0), test_logical_* || short-circuit assignment chains kept returning x, conditional_for_control_flow ternary-with-side-effects 0 vs plain 1, f1 struct field comma warns 1 (struct field is i32). foo/test_logical_foo* become plain fns returning 0 (cannot name `test` alone, test_logical_* ok). Each fn returns count of its upstream warnings; main added (C has none). Globals i/j top-level var i32 kept and, being mutated, are touched only
// inside pr4806's statement-form unsafe block (E401).
var i: i32 = 0;
var j: i32 = 0;
fn foo() -> i32 { return 0; }
fn pr4806() -> i32 {
    var n: i32 = 0;
    var r: i32 = 0;
    unsafe {
    r = foo(); n += 1;
    r = foo();
    var t: i32 = i; if (t == -999) { n += 100; } n += 1;
    t = i; if (t == -999) { n += 100; } n += 1; r = foo();
    r = foo(); t = i; if (t == -999) { n += 100; } n += 1;
    t = i; if (t == -999) { n += 100; } n += 1; t = j; if (t == -999) { n += 100; } n += 1; r = foo();
    t = i; if (t == -999) { n += 100; } n += 1; r = foo(); t = j; n += 1;
    r = foo(); t = i; n += 1; t = j; if (t == -999) { n += 100; } n += 1;
    i += 1;
    i += 1; r = foo();
    r = foo(); i += 1;
    i += 1; t = j; if (t == -999) { n += 100; } n += 1; r = foo();
    i += 1; r = foo(); t = j; n += 1;
    r = foo(); i += 1; t = j; n += 1;
    t = i; if (t == -999) { n += 100; } n += 1; j += 1; r = foo();
    t = i; if (t == -999) { n += 100; } n += 1; r = foo(); j += 1;
    r = foo(); t = i; if (t == -999) { n += 100; } n += 1; j += 1;
    i += 1; j += 1; r = foo();
    i += 1; r = foo(); j += 1;
    r = foo(); i += 1; j += 1;
    r = foo();
    r = foo();
    t = 1; if (t == -999) { n += 100; } n += 1;
    t = 1; if (t == -999) { n += 100; }
    var pi: i32 = 0;
    var pj: i32 = 0;
    t = pi; if (t == -999) { n += 100; } n += 1;
    t = pj; if (t == -999) { n += 100; }
    n += 1;
    t = i; if (t == -999) { n += 100; } n += 1;
    if (r == -999) { n += 100; }
    }
    return n;
}
fn test_logical_foo1() -> i32 { return 1; }
fn test_logical_foo2() -> i32 { return 2; }
fn test_logical_foo3() -> i32 { return 3; }
fn test_logical_bar() -> i32 {
    var x: i32 = 0;
    x = test_logical_foo1();
    if (x == 0) { x = test_logical_foo2(); }
    if (x == 0) { x = test_logical_foo3(); }
    var c: i32 = 0;
    if (x != 0) { c = 1; } else { c = test_logical_foo1(); }
    if (c == -999) { return -1; }
    return x;
}
fn conditional_for_control_flow(cond: i32, x_in: i32, y_in: i32) -> i32 {
    var x: i32 = x_in;
    var y: i32 = y_in;
    var n: i32 = 0;
    if (cond == 0) { y += 1; } else { if (x == -999) { n += 100; } }
    if (cond == 0) { if (y == -999) { n += 100; } } else { x += 1; }
    if (cond == 0) { x = x + y; } else { x += 1; }
    var t: i32 = 0;
    if (cond == 0) { t = y; } else { t = x; }
    n += 1;
    if (t == -999) { n += 100; }
    if (x == -999) { n += 100; }
    if (y == -999) { n += 100; }
    return n;
}
struct s0 { f0: i32 }
fn f0_decl(a: i32) -> i32 { if (a == -999) { return 1; } return a; }
fn f1(a: s0) -> i32 {
    var v: i32 = a.f0 + 1;
    var w: i32 = 10;
    if (v == -999) { return 100; }
    if (w == -999) { return 100; }
    var r: i32 = f0_decl(w);
    if (r == -999) { return 100; }
    return 1;
}
fn unevaluated_operands() -> i32 {
    var val: i32 = 0;
    var n: i32 = 0;
    val += 1; n += 1;
    val += 1; n += 1;
    val += 1; n += 1;
    val += 1;
    val += 1;
    val = 1;
    if (val == -999) { n += 100; }
    val += 1;
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (pr4806() != 20) { bad += 1; }
    if (test_logical_bar() != 1) { bad += 1; }
    if (conditional_for_control_flow(0, 5, 7) != 1) { bad += 1; }
    if (conditional_for_control_flow(1, 5, 7) != 1) { bad += 1; }
    var s: s0 = s0 { f0: 3 };
    if (f1(s) != 1) { bad += 1; }
    if (unevaluated_operands() != 3) { bad += 1; }
    return bad;
}
