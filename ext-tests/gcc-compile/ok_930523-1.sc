// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930523-1.c
// tags: portable c89
// c-note: uninitialized locals are zero/null-initialized. The
// c-note: do-while becomes while (true) with a break when
// c-note: vertex2 / 65536 is 0; while (--n) is sequenced as
// c-note: decrement-then-test; the condition assignments
// c-note: (e1 += dx1) and (e2 += dx2) are sequenced before their
// c-note: tests. Reading the global v and the *a2 update are
// c-note: inside unsafe.
var v: i32 = 0;
fn f() -> void {
    var a1: ptr c_ulong = null;
    var a2: ptr c_ulong = null;
    var vertex2: i32 = 0;
    var c: i32 = 0;
    var x1: i32 = 0;
    var x2: i32 = 0;
    var dx1: i32 = 0;
    var dx2: i32 = 0;
    var dy1: i32 = 0;
    var dy2: i32 = 0;
    var e1: i32 = 0;
    var e2: i32 = 0;
    var s2: i32 = 0;
    var m: c_ulong = 0;
    var b: c_ulong = 0;
    var n: i32 = 0;
    var r: c_ulong = 0;
    var aba: i32 = 0;
    while (true) {
        if (dx2 >= dy2) {
            dx2 = dx2 % dy2;
        }
        if (dx2 >= dy2) {
            s2 = -(dx2 / dy2);
            dx2 = dx2 % dy2;
        }
        if ((vertex2 / 65536) == 0) {
            break;
        }
    }
    while (true) {
        c = x2;
        a2 = a1;
        var vv: i32 = 0;
        unsafe {
            vv = v;
        }
        if (vv != 0) {
            a2 = null;
        }
        if ((c + n) != 0) {
            m = b << (c * 8);
            unsafe {
                *a2 = (((*a2) & (~m)) | (r & m));
            }
            n = n + c;
            while (true) {
                n -= 1;
                if (n == 0) {
                    break;
                }
            }
        }
        a1 = null;
        x1 += 0;
        e1 = e1 + dx1;
        if (e1 != 0) {
            e1 = e1 - dy1;
        }
        x2 = x2 + s2;
        e2 = e2 + dx2;
        if (e2 != 0) {
            e2 = e2 - dy2;
        }
    }
}
