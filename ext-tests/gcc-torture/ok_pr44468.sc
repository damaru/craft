// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44468.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: offsetof(R, a) and offsetof(Q, a) are concretized to 4 (the
// c-note: offset of S after one int/float); test1/test3 byte offset
// c-note: sizeof(int) is 4; (void *) casts become ptr casts between
// c-note: the named types inside unsafe; s is a var global.
struct S { i: i32, j: i32 }
struct R { k: i32, a: S }
struct Q { k: f32, a: S }
var s: Q = Q { k: 0.0, a: S { i: 0, j: 0 } };
extern "C" {
    fn abort() -> void;
}
fn test1(q: ptr void) -> i32 {
    var qp: ptr void = q;
    var b: ptr S = null;
    var r: i32 = 0;
    unsafe {
        var bp: ptr c_char = (qp as ptr c_char) + 4;
        b = bp as ptr S;
        s.a.i = 0;
        (*b).i = 3;
        r = s.a.i;
    }
    return r;
}
fn test2(q: ptr void) -> i32 {
    var qp: ptr void = q;
    var b: ptr S = null;
    var r: i32 = 0;
    unsafe {
        var rp: ptr R = qp as ptr R;
        b = (&(*rp).a) as ptr S;
        s.a.i = 0;
        (*b).i = 3;
        r = s.a.i;
    }
    return r;
}
fn test3(q: ptr void) -> i32 {
    var qp: ptr void = q;
    var r: i32 = 0;
    unsafe {
        var bp: ptr c_char = (qp as ptr c_char) + 4;
        var b: ptr S = bp as ptr S;
        s.a.i = 0;
        (*b).i = 3;
        r = s.a.i;
    }
    return r;
}
fn main() -> i32 {
    var off_r: usize = 4;
    var off_q: usize = 4;
    if (sizeof(f32) != sizeof(i32)) {
        return 0;
    }
    if (off_r != sizeof(i32)) {
        return 0;
    }
    if (off_q != sizeof(i32)) {
        return 0;
    }
    unsafe {
        s.a.i = 1;
        s.a.j = 2;
    }
    var sp: ptr void = null;
    unsafe {
        sp = (&s) as ptr void;
    }
    if (test1(sp) != 3) {
        abort();
    }
    unsafe {
        s.a.i = 1;
        s.a.j = 2;
    }
    var sp2: ptr void = null;
    unsafe {
        sp2 = (&s) as ptr void;
    }
    if (test2(sp2) != 3) {
        abort();
    }
    unsafe {
        s.a.i = 1;
        s.a.j = 2;
    }
    var sp3: ptr void = null;
    unsafe {
        sp3 = (&s) as ptr void;
    }
    if (test3(sp3) != 3) {
        abort();
    }
    return 0;
}
