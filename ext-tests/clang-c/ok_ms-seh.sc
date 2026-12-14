// source: refs/rust/src/llvm-project/clang/test/Parser/ms-seh.c
// tags: parser ms-extensions
// review: ok
// c-note: upstream -verify f/g/h: each __try form is malformed in a
// different way — f has __try a (expected '{') and a missing
// __except/__finally block, g has __except(1) a, h has __finally a — all
// expected-errors (with expression-result-unused warnings). SafeC has no
// MS SEH __try/__except/__finally at all, so every block is dropped: f/g/h
// become well-formed void fns keeping only the `int a` local initialised
// to 0 and an explicit assignment to it where the orphan expression was.
// main added for run mode (the C test has none), calls f/g/h, returns 0.
fn f() -> void {
    var a: i32 = 0;
    a = 0;
}

fn g() -> void {
    var a: i32 = 0;
    a = 0;
}

fn h() -> void {
    var a: i32 = 0;
    a = 0;
}

fn main() -> i32 {
    f();
    g();
    h();
    return 0;
}
