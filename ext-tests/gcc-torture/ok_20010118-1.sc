// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010118-1.c
// tags: portable c89 needs-libc
// c-note: A is named at item level. bar params x,y,w,h are var because they
// c-note: are updated or address-taken. Pointer field accesses, &w/&h and the
// c-note: ptr casts are inside unsafe. double expressions use explicit as f64.
struct A {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    e: i32,
    f: i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo(v: ptr A, w: i32, x: i32, y: ptr i32, z: ptr i32) -> void {
}
fn bar(v: ptr A, var x: i32, var y: i32, var w: i32, var h: i32) -> void {
    unsafe {
        if ((*v).a != x || (*v).b != y) {
            var oldw: i32 = w;
            var oldh: i32 = h;
            var e: i32 = (*v).e;
            var f: i32 = (*v).f;
            var dx: i32 = 0;
            var dy: i32 = 0;
            foo(v, 0, 0, (&w) as ptr i32, (&h) as ptr i32);
            dx = ((((oldw - w) as f64) * (e as f64)) / 2.0) as i32;
            dy = ((((oldh - h) as f64) * (f as f64)) / 2.0) as i32;
            x += dx;
            y += dy;
            (*v).a = x;
            (*v).b = y;
            (*v).c = w;
            (*v).d = h;
        }
    }
}
fn main() -> i32 {
    var w: A = A { a: 100, b: 110, c: 20, d: 30, e: -1, f: -1 };
    var wp: ptr A = null;
    unsafe {
        wp = (&w) as ptr A;
    }
    bar(wp, 400, 420, 50, 70);
    if (w.d != 70) {
        abort();
    }
    exit(0);
    return 0;
}
