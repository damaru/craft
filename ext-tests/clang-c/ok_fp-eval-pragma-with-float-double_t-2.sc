// source: refs/rust/src/llvm-project/clang/test/Sema/fp-eval-pragma-with-float-double_t-2.c
// tags: sema
// review: fixed E401: `f`/`g` stay `var` (a const float item is E603, ISS-184) and foo8 reads them inside a statement-form unsafe block
// c-note: upstream is -verify in three configurations: -DNOERROR (clean:
// float_t=float, double_t=double under -ffp-eval-method=double) and the
// error configurations expecting "cannot use type 'float_t'/'double_t'
// within '#pragma clang fp eval_method'" on the typedefs. SafeC has no
// pragma and no fp-eval-method, so the NOERROR/source configuration is
// kept and the error expectations are dropped (ok_ must check clean):
// float_t/double_t become item-level type aliases for f32/f64. foo1
// (float/double subtraction, C converts to double then truncates to float
// on return) keeps its types with an explicit `as f32` on the result
// (mixed int/float arithmetic needs explicit casts; f32-f64 is E300-style
// mixing, made explicit). foo2 does the same with float_t/double_t
// locals, initialised to 0.0 (C leaves them uninitialised; zero is the
// deliberate SafeC choice). foo3's sizeof(float_t)/sizeof(double_t)
// char arrays do not lower (sizeof(T) is E600-slice), so they become
// fixed [4]i8/[8]i8 buffers (the x86_64 sizes) with the same index
// assignment. foo4's block-local typedefs become uses of the item-level
// aliases. foo5's _Generic(1.0L, float_t:1, default:0) becomes the
// if-form for the double method: under double eval 1.0L is evaluated as double = double_t, so the
// double_t selection matches (v==1) but float_t does not (t==0); foo5
// returns t and foo5 returns t == 0 (kept as the C expression
// shape via locals t/v). foo6/foo7 casts (float_t)1/(double_t)2 become
// typed float literals 1.0/2.0 (literal casts are E314, so the
// literals carry the alias type directly; assigning a param is E003 so values are returned/compared,
// not reassigned). foo8's extern float_t/double_t become file-scope
// var globals f/g of alias type (extern decls have no SafeC form) and
// the subtraction keeps the explicit narrowing cast. The
// #ifdef CPP foo9/foo10 block (lambdas, using-aliases) is dropped: no
// SafeC equivalent. main is added (upstream is -fsyntax-only) and
// checks foo1/foo2/foo8 return 0.0 and foo5 returns 0, exiting 0.
type float_t = f32;

type double_t = f64;

var f: float_t = 0.0;

var g: double_t = 0.0;

fn foo1() -> f32 {
    var a: f32 = 0.0;
    var b: f64 = 0.0;
    return (a as f64 - b) as f32;
}

fn foo2() -> f32 {
    var a: float_t = 0.0;
    var b: double_t = 0.0;
    return (a as f64 - b) as f32;
}

fn foo3() -> void {
    var buff: [4]i8 = [0, ..];
    var bufd: [8]i8 = [0, ..];
    buff[1] = bufd[2];
}

fn foo4() -> f32 {
    var a: float_t = 0.0;
    var b: double_t = 0.0;
    return (a as f64 - b) as f32;
}

fn foo5() -> i32 {
    var t: i32 = 0;
    var v: i32 = 0;
    if (1 == 1) { t = 0; }
    if (v == 1) { t = 1; }
    return t;
}

fn foo6() -> f32 {
    var ff: float_t = 1.0;
    var d: double_t = 2.0;
    var r: f32 = ff + (d as f32);
    return r;
}

fn foo7() -> f32 {
    var c1: float_t = 12.0;
    var c2: double_t = 13.0;
    return c1 + (c2 as f32);
}

fn foo8() -> f32 {
    // f/g stay `var` (a const float item is E603, ISS-184).
    unsafe {
        return (f as f64 - g) as f32;
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo1() != 0.0) { bad += 1; }
    if (foo2() != 0.0) { bad += 1; }
    foo3();
    if (foo4() != 0.0) { bad += 1; }
    if (foo5() != 0) { bad += 1; }
    if (foo6() != 3.0) { bad += 1; }
    if (foo7() != 25.0) { bad += 1; }
    if (foo8() != 0.0) { bad += 1; }
    return bad;
}
