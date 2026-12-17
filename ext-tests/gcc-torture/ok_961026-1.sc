// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961026-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameter normalized to a typed param. The fn named
// c-note: test is renamed test_fn (test shadows a prelude name).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test_fn(arg: i32) -> i32 {
    if (arg > 0 || arg == 0) {
        return 0;
    }
    return -1;
}
fn main() -> i32 {
    if (test_fn(0) != 0) {
        abort();
    }
    if (test_fn(-1) != -1) {
        abort();
    }
    exit(0);
    return 0;
}
