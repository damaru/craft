// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960219-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(i: i32) -> void {
    if (((1 << i) & 1) == 0) {
        abort();
    }
}
fn main() -> i32 {
    f(0);
    exit(0);
    return 0;
}
