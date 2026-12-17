// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021118-3.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(x: i32) -> i32 {
    if (x == -2 || -x - 100 >= 0) {
        abort();
    }
    return 0;
}
fn main() -> i32 {
    foo(-3);
    foo(-99);
    exit(0);
    return 0;
}
