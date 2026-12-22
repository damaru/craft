// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950706-1.c
// tags: portable c89 needs-libc
// c-note: (n > 0) - (n < 0) becomes ((n > 0) as i32) - ((n < 0) as i32).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(n: i32) -> i32 {
    return ((n > 0) as i32) - ((n < 0) as i32);
}
fn main() -> i32 {
    if (f(0 - 1) != 0 - 1) {
        abort();
    }
    if (f(1) != 1) {
        abort();
    }
    if (f(0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
