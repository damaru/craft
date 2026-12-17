// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030120-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() diverges;
}
fn foo(status: i32) -> i32 {
    var s: i32 = 0;
    if (status == 1) {
        s = 1;
    }
    if (status == 3) {
        s = 3;
    }
    if (status == 4) {
        s = 4;
    }
    return s;
}
fn main() -> i32 {
    if (foo(3) != 3) {
        abort();
    }
    return 0;
}
