// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr88714.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; globals t/o are renamed gt/go; pointer
// c-note: field reads/writes and *o go through local pointer copies
// c-note: inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: i32, b: i32, c: i32, d: ptr i32 }
struct T { e: ptr i32, f: ptr i32, g: ptr i32 }
var gt: ptr T = null;
var go: ptr i32 = null;
fn bar(x: ptr i32, y: i32, z: i32, w: i32) -> void {
    if (w == -1) {
        if (x != null || y != 0 || z != 0) {
            abort();
        }
    } else {
        var tg: ptr i32 = null;
        unsafe {
            var tp: ptr T = gt;
            tg = (*tp).g;
        }
        if (w != 0 || x != tg || y != 0 || z != 12) {
            abort();
        }
    }
}
fn foo(x: ptr S, y: ptr S, z: ptr i32, w: i32) -> void {
    var xp: ptr S = x;
    var yp: ptr S = y;
    var op: ptr i32 = null;
    unsafe {
        op = go;
        *op = w;
    }
    if (w != 0) {
        bar(null, 0, 0, -1);
    }
    unsafe {
        (*xp).d = z;
    }
    var yd: ptr i32 = null;
    unsafe {
        yd = (*yp).d;
    }
    if (yd != null) {
        unsafe {
            (*yp).c = (*yp).c + yd[0];
        }
    }
    var tg: ptr i32 = null;
    var yc: i32 = 0;
    unsafe {
        var tp: ptr T = gt;
        tg = (*tp).g;
        yc = (*yp).c;
    }
    bar(tg, 0, yc, 0);
}
fn main() -> i32 {
    var a: [4]i32 = [8, 9, 10, 11];
    var s: S = S { a: 1, b: 2, c: 3, d: (&a[0]) as ptr i32 };
    var u: T = T { e: null, f: null, g: (&a[3]) as ptr i32 };
    unsafe {
        go = (&a[2]) as ptr i32;
        gt = (&u) as ptr T;
    }
    foo((&s) as ptr S, (&s) as ptr S, (&a[1]) as ptr i32, 5);
    if (s.c != 12) {
        abort();
    }
    var ap1: ptr i32 = (&a[1]) as ptr i32;
    if (s.d != ap1) {
        abort();
    }
    return 0;
}
