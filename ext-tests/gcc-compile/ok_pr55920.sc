// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55920.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((packed)) on struct A is dropped (its
// c-note: single c_uint field has the same layout unpacked).
// c-note: __builtin_memcpy becomes memcpy via cinclude string.h.
// c-note: x->b reads and the argument casts are inside unsafe.
struct A {
    a: c_uint
}
struct B {
    b: i32,
    c: [16]c_uchar
}
extern "C" {
    fn bar(a: A) -> void;
}
use sm = cinclude("string.h");
fn foo(x: ptr B) -> void {
    var a: A = A { a: 0 };
    var xb: i32 = 0;
    unsafe {
        xb = (*x).b;
    }
    if (xb != 0) {
        var dst: ptr void = null;
        var src: ptr const void = null;
        unsafe {
            dst = (&a.a) as ptr void;
            src = (&(*x).c[0]) as ptr const void;
        }
        sm.memcpy(dst, src, sizeof(A));
    } else {
        a.a = 0;
    }
    bar(a);
}
