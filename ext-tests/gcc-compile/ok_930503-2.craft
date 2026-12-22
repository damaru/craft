// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930503-2.c
// tags: portable c89
// c-note: the function-local struct definition moves to file
// c-note: scope as r_s (local type definitions are not accepted).
// c-note: g is given an extern C declaration taking the struct by
// c-note: value; f (implicit int) adds a fall-off return 0.
struct r_s {
    x: c_char
}
extern "C" {
    fn g(v: r_s) -> i32;
}
fn f() -> i32 {
    var r: r_s = r_s { x: 0 };
    g(r);
    return 0;
}
