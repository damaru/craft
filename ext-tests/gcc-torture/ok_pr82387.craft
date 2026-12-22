// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82387.c
// tags: portable c89
// c-note: the 70-element struct array initializer is written with the
// c-note: [elem, ..] fill; j.b && (f = 0) is sequenced as an if; global
// c-note: f is accessed inside unsafe.
struct A { b: i32 }
var f: i32 = 1;
fn foo() -> A {
    var h: [70]A = [A { b: 1 }, ..];
    return h[24];
}
fn main() -> i32 {
    var i1: A = foo();
    var j: A = i1;
    var fv: i32 = 0;
    unsafe {
        if (j.b != 0) {
            f = 0;
        }
        fv = f;
    }
    return fv;
}
