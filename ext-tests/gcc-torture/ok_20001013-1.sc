// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001013-1.c
// tags: portable c89 needs-libc
// c-note: z is a file-scope var struct; taking its address in main is unsafe.
// c-note: p->b and p->a become (*p).b and (*p).a inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
struct x {
    a: i32,
    b: i32,
}
var z: x = x { a: -4028, b: 4096 };
fn foo(p: ptr x, y: i32) -> i32 {
    unsafe {
        if ((y & 0xff) != y || -((*p).b) >= (*p).a) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var p: ptr x = null;
    unsafe {
        p = (&z) as ptr x;
    }
    if (foo(p, 10) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
