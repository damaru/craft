// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr15296.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attributes are dropped. __INTPTR_TYPE__ becomes
// c-note: isize (typedef W). The gotos l0/l3/l4 become structured control
// c-note: flow: l0 is the (never entered for the given arguments) test
// c-note: v0 < v1 as a while loop, and l3 is reached through a boolean
// c-note: flag selecting the branch body. Union field reads/writes and
// c-note: pointer arithmetic are inside unsafe through copied pointers;
// c-note: c[0]/c[1] offsets are spelled by pointer arithmetic on cptr.
// c-note: The "" string argument to g becomes a local [1]c_char array.
// c-note: (W)uv is the address of uv[0] cast to isize inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type W = isize;
union u0 { r: ptr u0, i: W }
struct s1 { m0: ptr ptr u0, m1: [4]u0 }
fn f(a: ptr void, b: ptr s1, h: ptr const u0, v0i: W, v1i: W, v4i: W) -> void {
    var bp: ptr s1 = b;
    var v0l: W = v0i;
    var v1l: W = v1i;
    var e: ptr u0 = null;
    var k: ptr u0 = null;
    var v5: ptr ptr u0 = null;
    var cptr: ptr u0 = null;
    var dptr: ptr ptr u0 = null;
    var empty: [1]c_char = [0];
    var ep: ptr c_char = (&empty[0]) as ptr c_char;
    unsafe {
        v5 = (*bp).m0;
        cptr = (&(*bp).m1[0]) as ptr u0;
    }
    unsafe {
        if (v5 != null) {
            dptr = (&v5[0]) as ptr ptr u0;
        }
    }
    while (v0l < v1l) { }
    var go_l3: bool = false;
    if (v0l == 0) {
        go_l3 = true;
    } else {
        v0l = v4i;
        if (v0l != 0) { go_l3 = true; }
    }
    if (go_l3) {
        var c0p: ptr u0 = null;
        var c1p: ptr u0 = null;
        unsafe {
            c0p = cptr + 0;
            c1p = cptr + 1;
            (*c0p).i = v0l;
            e = (*c1p).r;
        }
        if (e != null) { g(a, ep); }
        unsafe { e = (*c0p).r; }
        if (e == null) { g(a, ep); }
        unsafe {
            k = e + 2;
            (*k).r = (*c1p).r;
        }
    } else {
        var c0q: ptr u0 = null;
        unsafe {
            c0q = cptr + 0;
            (*c0q).r = *dptr;
            v1l = -1;
            e = (*c0q).r;
        }
        if (e != null) { g(a, ep); }
        unsafe {
            k = e + 3;
            (*k).i = v1l;
        }
    }
}
fn g(a: ptr void, b: ptr c_char) -> void {
    abort();
}
fn main() -> i32 {
    var uv: [4]u0 = [u0 { i: 111 }, u0 { i: 222 }, u0 { i: 333 }, u0 { i: 444 }];
    var s: s1 = s1 { m0: null, m1: [u0 { i: 555 }, u0 { i: 0 }, u0 { i: 999 }, u0 { i: 777 }] };
    var uv_int: W = 0;
    unsafe { uv_int = ((&uv[0]) as ptr u0) as W; }
    var anull: ptr void = null;
    var hnull: ptr const u0 = null;
    f(anull, (&s) as ptr s1, hnull, 20000, 10000, uv_int);
    var m10: W = 0;
    var m11: W = 0;
    var m12: W = 0;
    var m13: W = 0;
    var u0v: W = 0;
    var u1v: W = 0;
    var u2v: W = 0;
    var u3v: W = 0;
    unsafe {
        m10 = s.m1[0].i;
        m11 = s.m1[1].i;
        m12 = s.m1[2].i;
        m13 = s.m1[3].i;
        u0v = uv[0].i;
        u1v = uv[1].i;
        u2v = uv[2].i;
        u3v = uv[3].i;
    }
    if (m10 != uv_int || m11 != 0 || m12 != 999 || m13 != 777 || u0v != 111 || u1v != 222 || u2v != 0 || u3v != 444) { abort(); }
    exit(0);
    return 0;
}
