// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr27285.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. Field reads/writes and
// c-note: array indexing through the pointer parameters go through
// c-note: local pointer copies inside unsafe. c = 0xff << (8 - b) is
// c-note: done in i32 and truncated to c_uchar with as.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_uchar, b: c_uchar, c: c_uchar, d: [16]c_uchar }
fn foo(x: ptr S, y: ptr S) -> void {
    var xx: ptr S = x;
    var yy: ptr S = y;
    var a: i32 = 0;
    var bb: i32 = 0;
    var cc: c_uchar = 0;
    var d: ptr c_uchar = null;
    var e: ptr c_uchar = null;
    unsafe {
        bb = ((*xx).b) as i32;
        d = (&((*xx).d[0])) as ptr c_uchar;
        e = (&((*yy).d[0])) as ptr c_uchar;
    }
    while (bb != 0) {
        if (bb >= 8) {
            cc = 255 as c_uchar;
            bb -= 8;
        } else {
            cc = (((255 as i32) << (8 - bb)) as c_uchar);
            bb = 0;
        }
        unsafe {
            e[a as usize] = d[a as usize] & cc;
        }
        a += 1;
    }
}
fn main() -> i32 {
    var x: S = S { a: 0, b: 25 as c_uchar, c: 0, d: [170 as c_uchar, 187 as c_uchar, 204 as c_uchar, 221 as c_uchar, ..] };
    var y: S = S { a: 0, b: 0, c: 0, d: [0, ..] };
    foo((&x) as ptr S, (&y) as ptr S);
    if (x.d[0] != y.d[0] || x.d[1] != y.d[1] || x.d[2] != y.d[2] || (((x.d[3]) as i32) & 128) != ((y.d[3]) as i32)) {
        abort();
    }
    return 0;
}
