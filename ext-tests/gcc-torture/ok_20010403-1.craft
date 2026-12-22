// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010403-1.c
// tags: portable c89 needs-libc
// c-note: the pointer parameter in b is copied to a local pointer before the
// c-note: dereference update; the ternary in a is written as an if/else.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var e: i32 = 0;

fn a(x: i32, y: i32) -> void {
    var f: i32 = 0;
    if x != 0 {
        unsafe {
            f = e;
        }
    } else {
        f = 0;
    }
    var z: i32 = y;
    b((&y) as ptr i32);
    c(z, y);
    d(f);
}

fn b(y: ptr i32) -> void {
    var q: ptr i32 = y;
    unsafe {
        *q = *q + 1;
    }
}

fn c(x: i32, y: i32) -> void {
    if x == y {
        abort();
    }
}

fn d(x: i32) -> void {
}

fn main() -> i32 {
    a(0, 0);
    exit(0);
    return 0;
}
