// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/981130-1.c
// tags: portable c89 needs-libc
// c-note: K&R check parameters normalized; globals s1/s2 and taking
// c-note: &s1.a are in unsafe in main.
struct s {
    a: i32,
    b: i32,
}
var s1: s = s { a: 0, b: 0 };
var s2: s = s { a: 1, b: 2 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn check(a: i32, b: i32) -> void {
    if (a == b) {
        exit(0);
    } else {
        abort();
    }
}
fn main() -> i32 {
    var p: ptr i32 = null;
    var x: i32 = 0;
    unsafe {
        s1.a = 9;
        p = (&s1.a) as ptr i32;
        s1 = s2;
        x = *p;
    }
    check(x, 1);
    return 0;
}
