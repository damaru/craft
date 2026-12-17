// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41661.c
// tags: portable c89
// c-note: dg lines dropped. The (d == 1) int argument becomes a bool
// c-note: converted to 0/1 explicitly; bar(1) passes 1.0. Writing the
// c-note: var global g is inside unsafe.
var g: i32 = 0;
fn foo(x: i32) -> void {
    unsafe {
        g = x;
    }
}
fn bar(d: f64) -> void {
    var v: i32 = 0;
    if (d == 1.0) {
        v = 1;
    }
    foo(v);
}
fn baz(a: i32) -> void {
    bar(1.0);
}
