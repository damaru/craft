// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51856.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_bzero becomes memset from cinclude string.h
// c-note: with sizeof of the type. The uninitialised locals are
// c-note: zero-initialised (compile-only test); the read of the
// c-note: var global r and the z dereference are inside unsafe.
use st = cinclude("string.h");
struct B {
    b1: i32,
    b2: c_longlong,
    b3: c_longlong,
    b4: i32
}
struct C {
    c1: [40]c_char,
    c2: c_char,
    c3: [96]c_char,
    c4: [5]c_longlong,
    c5: c_longlong,
    c6: [596]c_char
}
var r: i32 = 0;
extern "C" {
    fn fn1(a: c_longlong) -> void;
    fn fn2(a: ptr c_char, b: i32) -> void;
    fn fn4() -> void;
    fn fn3(a: i32, b: ptr const c_char, c: i32, d: ptr c_char, e: i32, f: i32) -> i32;
}
fn foo(t: i32, u: i32, v: i32, w: i32, x: i32, y: i32, z: ptr B) -> void {
    var c: [512]c_char = [0, ..];
    var d: [512]c_char = [0, ..];
    var e: c_char = 0;
    var g: C = C {};
    var f: c_longlong = 0;
    var h: [255]c_longlong = [0, ..];
    var j: B = B {};
    var mz: ptr void = null;
    unsafe {
        mz = (&j) as ptr void;
        st.memset(mz, 0, sizeof(B));
    }
    if (y > w) {
        fn4();
    }
    var mg: ptr void = null;
    unsafe {
        mg = (&g) as ptr void;
        st.memset(mg, 0, sizeof(C));
    }
    g.c5 = h[0];
    var zv: c_longlong = f;
    if (z != null) {
        unsafe {
            zv = (*z).b3;
        }
    }
    fn1(zv);
    g.c2 = y as c_char;
    fn2((&d[0]) as ptr c_char, 256);
    var rv: i32 = 0;
    unsafe {
        rv = r;
    }
    var r3: i32 = fn3(rv, "", e as i32, (&c[0]) as ptr c_char, 0, 16);
    if (r3 != 0) {
        fn4();
    }
}
