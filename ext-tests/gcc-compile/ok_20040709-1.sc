// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040709-1.c
// tags: portable c89
// c-note: long double spelled f64 (no wider float type in SafeC).
// c-note: union field read sequenced inside unsafe.
union foo {
    ld: f64
}
var bar: foo = foo { ld: 0.0 };
fn sub(baz: foo) -> f64 {
    var v: f64 = 0.0;
    unsafe {
        v = baz.ld;
    }
    return v / 2.0;
}
