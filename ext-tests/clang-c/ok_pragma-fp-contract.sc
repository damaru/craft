// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-fp-contract.c
// tags: parser
// review: fixed f1 lost its invented `var y` so it matches the C body (`int x = 0` only)
// c-note: upstream is -verify syntax-only: `#pragma STDC FP_CONTRACT ON` after
// a statement in f1, inside struct S1 and inside union U1, and
// `#pragma clang fp reassociate/reciprocal` after a statement or with a bad
// `fast` argument are all expected-errors (pragma can only appear at file
// scope or at the start of a compound statement / in struct or union
// declaration / unexpected argument). SafeC has no preprocessor pragmas, so
// every pragma is dropped and the declarations and function bodies are kept:
// f1 keeps its `int x = 0`, f2 keeps its two (dropped) pragmas at the start of
// the body, S1/U1 keep their fields, and the fp helpers keep their C bodies
// with x/y as f32 (C `float`) so the arithmetic is type-homogeneous. main is
// added for run mode (upstream is -fsyntax-only) and checks the helpers.
struct S1 { f1: f32 }

union U1 { f1: f32, f2: f32 }

fn f1() -> void {
    var x: i32 = 0;
}

fn f2() -> void {
}

fn fp_reassoc_fail(a: f32, b: f32) -> f32 {
    var c: f32 = a + b;
    return c - b;
}

fn fp_reassoc_no_fast(a: f32, b: f32) -> f32 {
    return a - b;
}

fn fp_recip_fail(a: f32, b: f32) -> f32 {
    var c: f32 = a + b;
    return c - b;
}

fn fp_recip_no_fast(a: f32, b: f32) -> f32 {
    return a - b;
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    f1();
    f2();
    var s: S1 = S1 { f1: 1.0 };
    if (s.f1 != 1.0) { bad += 1; }
    var u: U1 = U1 { f1: 2.0 };
    if (u.f1 != 2.0) { bad += 1; }
    if (fp_reassoc_fail(5.0, 2.0) != 5.0) { bad += 1; }
    if (fp_reassoc_no_fast(5.0, 2.0) != 3.0) { bad += 1; }
    if (fp_recip_fail(5.0, 2.0) != 5.0) { bad += 1; }
    if (fp_recip_no_fast(5.0, 2.0) != 3.0) { bad += 1; }
    return bad;
} }
