// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51077.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin___memcpy_chk becomes memcpy from cinclude
// c-note: string.h and the __builtin_object_size argument is
// c-note: dropped; pointer formation and the y step are in unsafe.
use st = cinclude("string.h");
struct S {
    s: c_uchar,
    t: [256]c_uchar
}
fn foo(x: ptr const S, var y: ptr S, z: i32) -> void {
    var i: i32 = 0;
    for (i = 0; i < 8; i += 1) {
        var a: ptr const S = null;
        var dst: ptr c_uchar = null;
        var src: ptr const c_uchar = null;
        unsafe {
            a = (&x[i as usize]) as ptr const S;
            src = (&(*a).t[0]) as ptr const c_uchar;
            dst = (&(*y).t[0]) as ptr c_uchar;
        }
        var dv: ptr void = null;
        var sv: ptr const void = null;
        unsafe {
            dv = dst as ptr void;
            sv = src as ptr const void;
        }
        var mr: ptr void = st.memcpy(dv, sv, z as usize);
        unsafe {
            y = (&(*y).t[z as usize]) as ptr S;
        }
    }
}
