// source: refs/rust/src/llvm-project/clang/test/Sema/attr-msp430.c
// tags: sema msp430
// review: ok
// c-note: upstream (msp430 triple) expects a warning for interrupt on a
// variable, an error for a non-constant argument, an error for two
// arguments, warnings for a non-void return and for parameters, and an
// error for the out-of-bounds vector 64 (0..63 valid). SafeC has no
// attributes and no msp430 target, so each declaration becomes a plain
// item with its C signature: t becomes a global var, f (non-constant arg)
// and f2 (two args) become plain void fns, f3 keeps its int return, f4
// keeps its parameter, f5 (vector 64) becomes a plain fn, and the valid
// f6/f7 (vectors 0 and 63) are kept as plain fns. No diagnostics can be
// produced. Added main returning 0 (upstream is -fsyntax-only, no main).
var t: i32 = 0;

var i: i32 = 0;

fn f() -> void {
}

fn f2() -> void {
}

fn f3() -> i32 {
    return 0;
}

fn f4(a: i32) -> void {
    if (a != 0) { }
}

fn f5() -> void {
}

fn f6() -> void {
}

fn f7() -> void {
}

fn main() -> i32 {
    if (f3() != 0) { return 1; }
    f4(1);
    return 0;
}
