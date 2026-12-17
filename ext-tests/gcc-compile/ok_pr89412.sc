// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89412.c
// tags: portable c99 gcc-ext
// c-note: _Complex double is represented by the struct pair S
// c-note: (the C file casts its address to S); f = h takes the
// c-note: real part. Global accesses are inside unsafe.
struct S {
    a: f64,
    b: f64
}
var d: S = S { a: 0.0, b: 0.0 };
var e: i32 = 0;
var f: f64 = 0.0;
fn foo() -> void {
    var h: S = S { a: 0.0, b: 0.0 };
    unsafe {
        while (e != 0) {
            f = h.a;
            h = d;
        }
    }
}
