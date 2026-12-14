// source: refs/rust/src/llvm-project/clang/test/Sema/m68k-rtdcall.c
// tags: sema m68k c89
// review: fixed g -> const; the a_fp..d_fp writes are in statement-form unsafe (ISS-173)
// c-note: upstream expects m68k_rtd calling-convention diagnostics under
// -mrtd and without: no-prototype definitions, redeclarations with/without
// the attribute, variadic m68k_rtd, the attribute on a variable, with an
// argument, and on an empty-parameter function. SafeC has no calling
// conventions, no __attribute__, no fp globals that lower (a global fn-ptr
// is kept only as an i32 handle) and no variadic user functions, so every
// declaration is made well formed: the attribute is dropped everywhere
// (the dontwarn/nortd shapes), the conflicting redeclarations collapse to
// one definition each, the variadic forms become fixed-arity (a, ...) ->
// (a, b) stubs, the attribute-on-int becomes a plain var g, the
// attribute-with-argument becomes a plain prototype z(a), and the
// a/b/c/d function-pointer globals become i32 handles assigned 0. foo's
// implicit bar(arg) call is replaced by a local copy (assigning a param
// is E003 and bar has no declaration). main is added; the C test has none.
const g: i32 = 0;
var a_fp: i32 = 0;
var b_fp: i32 = 0;
var c_fp: i32 = 0;
var d_fp: i32 = 0;

fn nonvariadic1(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn nonvariadic2(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn variadic(a: i32, b: i32) -> i32 { return a + b; }

fn z(a: i32) -> i32 { return a; }

fn e0(a: i32) -> i32 { return a; }

fn foo(arg: i32) -> i32 {
    var v: i32 = arg;
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (nonvariadic1(1, 2, 3) != 6) { bad += 1; }
    if (nonvariadic2(1, 2, 3) != 6) { bad += 1; }
    if (variadic(1, 2) != 3) { bad += 1; }
    if (z(4) != 4) { bad += 1; }
    if (e0(5) != 5) { bad += 1; }
    if (foo(7) != 7) { bad += 1; }
    if (g != 0) { bad += 1; }
    unsafe { a_fp = 0; }
    unsafe { b_fp = 0; }
    unsafe { c_fp = 0; }
    unsafe { d_fp = 0; }
    return bad;
}
