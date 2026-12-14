// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3605.c
// tags: conformance c2y c23 c17 c11
// review: fixed c3605 and d3605 made const, c-note corrected (ISS-173)
// c-note: upstream is -verify plus -emit-llvm FileCheck for the C2y
// widening of _Generic: generic selections in an enum discriminant,
// a file-scope initializer, a char array initializer and a
// function-pointer initializer must be (usable in) constant contexts,
// with value_of_a/b/c/d/s/float checking the folded results (a=2 from
// the float controlling expression truncated to int, b=3, c=0,
// d=sizeof(c)=4, s="word", f=null called). SafeC has no _Generic in
// constant expressions, explicit enum discriminants are dropped by
// the emitter (implicit order + consts) and item-level str globals /
// global-from-global initialisers fail ("initializer element is not
// constant"), sizeof(T) is E600-slice, and null to a (function-)ptr
// param does not lower, so the shapes become: enums A3605/B3605 keep
// implicit discriminants and the generic results are recorded as
// consts sel_a=2 / sel_b=3 (the (double)2.5 as-int truncation and
// 2+1), their enumerators are used as the enum values; the globals
// c/d become var i32 initialised directly to the folded results
// (0 and 4, sizeof(c) inlined as the i32 size), with the controlling
// (float*)0 dropped as the default association is what is kept;
// char s[] becomes a str local formed in value_of_s (str has no ==
// or length, checked by first element 'w'=119); and
// float (*f)(void) = _Generic(1, default:(void*)0) becomes a
// zero-parameter f32 function pointer initialised to the null
// stand-in fn null_f3605 (returning 0.0) through an if-expression on
// the i32 selector 1, so f() stays callable. main is added (upstream
// C has none) and sums the value_of_* checks.
enum A3605 { a3605 }

enum B3605 { b3605 }

const sel_a3605: i32 = 2;
const sel_b3605: i32 = 3;

const c3605: i32 = 0;
const d3605: i32 = 4;

fn value_of_a3605() -> i32 {
    var ev: A3605 = A3605.a3605;
    var bad: i32 = 0;
    if (sel_a3605 != 2) { bad += 1; }
    if ((ev as i32) != 0) { bad += 1; }
    return bad;
}

fn value_of_b3605() -> i32 {
    var ev: B3605 = B3605.b3605;
    var bad: i32 = 0;
    if (sel_b3605 != 3) { bad += 1; }
    if ((ev as i32) != 0) { bad += 1; }
    return bad;
}

fn value_of_c3605() -> i32 {
    var bad: i32 = 0;
    if (c3605 != 0) { bad += 1; }
    return bad;
}

fn value_of_d3605() -> i32 {
    var bad: i32 = 0;
    if (d3605 != 4) { bad += 1; }
    return bad;
}

fn null_f3605() -> f32 { return 0.0; }

fn value_of_s3605() -> i32 {
    var bad: i32 = 0;
    var s: str = "word";
    if (s[0] != 119) { bad += 1; }
    return bad;
}

fn value_of_float3605() -> i32 {
    var bad: i32 = 0;
    var sel: i32 = 1;
    var f: () -> f32 = if (sel == 1) { null_f3605 } else { null_f3605 };
    var v: f32 = f();
    if (v != 0.0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (value_of_a3605() != 0) { bad += 1; }
    if (value_of_b3605() != 0) { bad += 1; }
    if (value_of_c3605() != 0) { bad += 1; }
    if (value_of_d3605() != 0) { bad += 1; }
    if (value_of_s3605() != 0) { bad += 1; }
    if (value_of_float3605() != 0) { bad += 1; }
    return bad;
}
