// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021119-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() diverges;
}
fn foo(i: i32) -> i32 {
    var r: i32 = 0;
    r = (80 - 4 * i) / 20;
    return r;
}
fn main() -> i32 {
    if (foo(1) != 3) {
        abort();
    }
    return 0;
}
