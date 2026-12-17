// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17273.c
// tags: portable c99 needs-cpp
// c-note: #define bool _Bool becomes the SafeC bool parameter type.
// c-note: Compound literals (struct B){}/(struct A){} become empty
// c-note: struct literals; &D1592->a is (&(*D1592).a) inside unsafe.
struct A {
    i: i32
}
struct B {
    a: A
}
extern "C" {
    fn f(a: ptr A, b: ptr A) -> void;
}
fn bar(b: bool) -> void {
    var D1601: ptr B = null;
    var D1576: A = A { };
    var D1593: ptr A = null;
    var D1592: ptr B = null;
    var D1575: B = B { };
    D1575 = B { };
    if (b) {
        D1592 = (&D1575) as ptr B;
    } else {
        D1592 = (&D1575) as ptr B;
    }
    unsafe {
        D1593 = (&(*D1592).a) as ptr A;
    }
    D1576 = A { };
    f(D1593, (&D1576) as ptr A);
}
