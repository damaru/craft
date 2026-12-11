// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-11.c
// tags: portable needs-cpp c23
// c-note: dg-do compile -std=c23; the test declares a struct with the
// designated_init attribute and initializes .b with
// #embed __FILE__ limit(128), expecting the warning "positional
// initialization of field in 'struct' declared with
// 'designated_init' attribute". SafeC has no preprocessor, no
// #embed and no designated_init attribute, so the embed
// hand-expands to 47 ('/'), the first byte of embed-11.c, and the
// struct initializer is written in field order (e zero-filled).
// The warning has no SafeC counterpart. main is added (compile-only
// C file, no main).
struct S {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    e: [128]c_uchar,
}
var s: S = S { a: 1, b: 47, c: 0, d: 0, e: [0, ..] };
fn main() -> i32 {
    return 0;
}
