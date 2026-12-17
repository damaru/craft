// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49029.c
// tags: portable c89 gcc-ext
// c-note: the volatile packed bit-fields (f:11, g:30) become plain
// c-note: c_uint/i32 fields: the test only reads g, so bit-field layout
// c-note: and sizeof are unobserved; packed/volatile are dropped.
// c-note: the read of the var global a is inside unsafe.
struct S {
    f: c_uint,
    g: i32
}
struct T {
    h: S
}
var a: T = T { h: S { f: 0, g: 0 } };
extern "C" {
    fn foo(v: i32) -> void;
}
fn bar() -> void {
    var gv: i32 = 0;
    unsafe {
        gv = a.h.g;
    }
    foo(gv);
}
