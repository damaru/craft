// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961122-2.c
// tags: portable c89 needs-libc
// c-note: the boolean result is sequenced into a 0/1 i32 return.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: i32) -> i32 {
    if ((a >= 0 && a <= 10) && !(a >= 0)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (f(0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
