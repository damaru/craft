// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090303-1.c
// tags: portable c89
// c-note: r and s prototypes become extern "C" declarations; arrays are
// c-note: passed as (&a[0]) as ptr c_ushort. The c[-1] read is sequenced
// c-note: through a pointer one element before c[0], inside unsafe.
extern "C" {
    fn r(p: ptr c_ushort) -> i32;
    fn s(a: ptr c_ushort, b: ptr c_ushort) -> void;
}
fn f(x: i32) -> i32 {
    var a: [1]c_ushort = [0];
    var c: [1]c_ushort = [0];
    var rv: i32 = r((&a[0]) as ptr c_ushort);
    if (rv != 0) {
        return x;
    }
    var cp: ptr c_ushort = null;
    unsafe {
        cp = (&c[0]) as ptr c_ushort;
    }
    var cv: c_ushort = 0;
    unsafe {
        cv = *(cp - 1);
    }
    if (cv != 0) {
        s((&a[0]) as ptr c_ushort, (&c[0]) as ptr c_ushort);
    }
    return 0;
}
