// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000412-1.c
// tags: portable c89
// c-note: typedef struct s1 becomes a named struct s1. The cast of &a
// c-note: through ptr void to ptr c_uchar is inside unsafe.
struct s1 {
    a: c_short,
    b: c_short
}
extern "C" {
    fn g(b: ptr c_uchar) -> void;
}
fn f() -> void {
    var a: s1 = s1 { a: 0, b: 0 };
    var b: ptr c_uchar = null;
    unsafe {
        b = (&a) as ptr void as ptr c_uchar;
    }
    g(b);
}
