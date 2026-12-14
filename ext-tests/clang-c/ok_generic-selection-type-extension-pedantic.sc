// source: refs/rust/src/llvm-project/clang/test/Parser/generic-selection-type-extension-pedantic.c
// tags: parser c2x
// review: ok
// c-note: upstream is -verify -pedantic: _Generic with a type name as
// controlling operand is a C2y extension (warning at the `int` type
// operand), while the plain expression form `12` is clean. SafeC has no
// _Generic, so both selections become a match on the controlling value:
// the type-form picks its int association (0), the expression-form picks
// int for 12 (0). (void) casts dropped. main added (upstream test() has
// the name; renamed here to keep a call site, returning 0).
fn test_ped() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn test_expr() -> i32 {
    var v: i32 = 0;
    match (12) {
        12 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn main() -> i32 {
    var r: i32 = test_ped();
    r += test_expr();
    if (r != 0) { return 1; }
    return 0;
}
