// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-2.c
// tags: portable c89 needs-libc
// c-note: recursion passes &x to the local copy; *y is dereferenced inside
// c-note: unsafe. main's (int *)0 becomes a null ptr i32 local; main keeps
// c-note: its argc/argv parameters.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: i32, y: ptr i32) -> i32 {
    var x: i32 = a;
    if (a == 0) {
        unsafe {
            return *y;
        }
    }
    return f(a - 1, (&x) as ptr i32);
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var np: ptr i32 = null;
    if (f(100, np) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
