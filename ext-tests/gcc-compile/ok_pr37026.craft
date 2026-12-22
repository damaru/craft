// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37026.c
// tags: portable c89
// c-note: the compound literal ((struct a) { foo(), 0 }) is built as a
// c-note: struct value first; field writes through c are in unsafe.
struct a {
    a1: c_long,
    a2: c_long,
}
struct b {
    b1: a,
    b2: a,
}
extern "C" {
    fn foo() -> i32;
}
fn bar(c: ptr b) -> void {
    var t: a = a { a1: foo() as c_long, a2: 0 };
    unsafe {
        (*c).b2 = t;
        (*c).b1 = t;
    }
}
