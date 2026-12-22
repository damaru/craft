// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82388.c
// tags: portable c89
// c-note: the {{0,0,0}} array initializer is written with the [elem, ..]
// c-note: fill; global e is accessed inside unsafe.
struct A { b: i32, c: i32, d: i32 }
var e: A = A { b: 0, c: 0, d: 0 };
fn foo() -> A {
    var h: [30]A = [A { b: 0, c: 0, d: 0 }, ..];
    return h[29];
}
fn main() -> i32 {
    var fv: i32 = 0;
    unsafe {
        e = foo();
        fv = e.b;
    }
    return fv;
}
