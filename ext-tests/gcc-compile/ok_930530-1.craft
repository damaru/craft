// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930530-1.c
// tags: portable c89
// c-note: the function-local struct definition moves to file
// c-note: scope as anon_s (local type definitions are not
// c-note: accepted). g is given an extern C declaration taking
// c-note: the struct by value four times; f (implicit int) adds
// c-note: a fall-off return 0.
struct anon_s {
    a: c_char,
    b: c_char
}
extern "C" {
    fn g(a: anon_s, b: anon_s, c: anon_s, d: anon_s) -> i32;
}
fn f() -> i32 {
    var x: anon_s = anon_s { a: 0, b: 0 };
    g(x, x, x, x);
    return 0;
}
