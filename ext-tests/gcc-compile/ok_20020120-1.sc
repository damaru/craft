// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020120-1.c
// tags: portable c89
// c-note: bar/baz are extern "C" declarations. static inline becomes a
// c-note: plain fn. The shifts in inl are done in c_uint. In foo, reads
// c-note: through x/a and indexing the ptr f32 z are inside unsafe.
struct A_s {
    a: ptr void,
    b: c_uint,
    c: c_uint,
    d: c_uint
}
struct B_s {
    e: ptr A_s
}
extern "C" {
    fn bar(a: ptr A_s) -> void;
    fn baz(a: ptr A_s) -> void;
}
fn inl(v: c_uint, w: c_uchar, x: c_uchar, y: c_uchar, z: c_uchar) -> c_uint {
    var wu: c_uint = w as c_uint;
    var xu: c_uint = x as c_uint;
    var yu: c_uint = y as c_uint;
    var zu: c_uint = z as c_uint;
    match (v) {
        2 => {
            return (((wu & (248 as c_uint)) << (8 as c_uint)) | ((xu & (252 as c_uint)) << (3 as c_uint)) | ((yu & (248 as c_uint)) >> (3 as c_uint)));
        }
        4 => {
            return ((zu << (24 as c_uint)) | (wu << (16 as c_uint)) | (xu << (8 as c_uint)) | yu);
        }
        default => {
            return 0;
        }
    }
}
fn foo(x: ptr B_s, y: i32, z: ptr f32) -> void {
    var a: ptr A_s = null;
    var xe: ptr A_s = null;
    unsafe {
        a = (*x).e;
        xe = (*x).e;
    }
    if (y != 0) {
        var xea: ptr void = null;
        unsafe {
            xea = (*xe).a;
        }
        if (xea != null) {
            bar(xe);
        }
    } else {
        var carr: [4]c_uchar = [0, ..];
        unsafe {
            carr[0] = z[0] as c_uchar;
            carr[1] = z[1] as c_uchar;
            carr[2] = z[2] as c_uchar;
            carr[3] = z[3] as c_uchar;
        }
        var ab: c_uint = 0;
        unsafe {
            ab = (*a).b;
        }
        var bval: c_uint = inl(ab, carr[0], carr[1], carr[2], carr[3]);
        var aa: ptr void = null;
        unsafe {
            aa = (*a).a;
        }
        if (aa != null) {
            bar(a);
        } else {
            baz(a);
        }
        unsafe {
            (*a).c = bval;
        }
    }
}
