// source: refs/rust/src/llvm-project/clang/test/Sema/sentinel-attribute.c
// tags: sema
// review: fixed read-only global `x` -> `const` (ISS-173)
// c-note: upstream is -verify for sentinel-attribute diagnostics. SafeC has
// no variadic fns and no sentinel attribute, so each declaration becomes a
// fixed-arity fn with a plain body: f1(a, ...) sentinel -> f1(a, b) returning
// a+b; f2 sentinel(1) -> f2(a, b); f3 sentinel("hello") (expected-error:
// non-integer) -> f3(a, b) with the string dropped; f4's four invalid forms
// (too many args, -1, sentinel(0, 2) parameter-2-not-0/1) collapse into one
// well-formed f4(a) returning a, since SafeC cannot keep four non-overloading
// declarations of f4 anyway; f5 (non-variadic sentinel warning) -> f5(a);
// f6 (no named arguments warning) -> f6(a). The sentinel on the variable x
// becomes a plain const. In g, f1(1, 0) (missing-sentinel warning; 0 is not a
// sentinel) becomes f1(1, 0) with 0 kept as the plain int argument, and the
// C fix-it (append a null sentinel) needs no SafeC form. main is added; it
// calls g() and checks the f1 sum.
const x: i32 = 0;

fn f1(a: i32, b: i32) -> i32 {
    return a + b;
}

fn f2(a: i32, b: i32) -> i32 {
    return a + b;
}

fn f3(a: i32, b: i32) -> i32 {
    return a + b;
}

fn f4(a: i32) -> i32 {
    return a;
}

fn f5(a: i32) -> i32 {
    return a;
}

fn f6(a: i32) -> i32 {
    return a;
}

fn g() -> i32 {
    return f1(1, 0);
}

fn main() -> i32 {
    if (g() != 1) { return 1; }
    if (f4(3) != 3) { return 2; }
    if (f5(4) != 4) { return 3; }
    if (f6(5) != 5) { return 4; }
    return x;
}
