// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51323.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped;
// c-note: global v is renamed vg and every access is inside unsafe;
// c-note: baz dereferences its pointer argument inside unsafe.
struct S_s { a: i32, b: i32, c: i32 }
var vg: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, z: i32) -> void {
    unsafe {
        if (x != vg || y != 0 || z != 9) {
            abort();
        }
    }
}
fn baz(p: ptr S_s) -> i32 {
    unsafe {
        return (*p).b;
    }
}
fn bar_fn(x: i32, y: S_s) -> void {
    var yp: ptr S_s = (&y) as ptr S_s;
    foo(baz(yp), 0, x);
}
fn main() -> i32 {
    var s: S_s = S_s { a: 0, b: 0, c: 0 };
    unsafe {
        vg = 3;
        s.a = vg - 1;
        s.b = vg;
        s.c = vg + 1;
    }
    bar_fn(9, s);
    unsafe {
        vg = 17;
        s.a = vg - 1;
        s.b = vg;
        s.c = vg + 1;
    }
    bar_fn(9, s);
    return 0;
}
