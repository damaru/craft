// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980602-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var i: i32 = 0;
    for (i = 1; i < 100; i += 1) {
    }
    if (i == 100) {
        exit(0);
    }
    abort();
    return 0;
}
