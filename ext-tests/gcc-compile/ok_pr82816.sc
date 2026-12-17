// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82816.c
// tags: portable c89
// c-note: the 3-bit bit-field b is rewritten as a plain i32 field; the
// c-note: field is only read (from zero-initialized globals), so the
// c-note: bit-field width is unobserved. Global accesses are in unsafe.
struct A {
    b: i32
}
var d: A = A { b: 0 };
var e: A = A { b: 0 };
var c: i32 = 0;
fn f() -> void {
    var g: c_char = 0;
    unsafe {
        g = (d.b * e.b) as c_char;
        c = g as i32;
    }
}
