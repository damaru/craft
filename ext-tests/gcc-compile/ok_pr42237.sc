// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42237.c
// tags: portable c89 gcc-ext
// c-note: dg -g line dropped. __attribute__((noinline)) is dropped
// c-note: (no layout/behaviour effect). extern data g1/g2 become var
// c-note: globals; accesses through b and to g1/g2 are in unsafe.
struct A {
    p: i32
}
struct B {
    n: A,
    m: A,
    x: i32,
    y: i32,
    z: i32
}
var g1: i32 = 0;
var g2: i32 = 0;
fn foo(b: ptr B) -> void {
    var t: i32 = 0;
    unsafe {
        t = (*b).n.p;
        g1 = t;
        (*b).n.p = t + 1;
        g2 = (*b).m.p;
        (*b).m = (*b).n;
    }
}
fn bar(b: ptr B) -> void {
    foo(b);
}
