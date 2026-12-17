// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr24142.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn f(var a: i32, b: i32) -> i32 {
    if (a == 1) {
        a = 0;
    }
    if (b == 0) {
        a = 1;
    }
    if (a != 0) {
        return 0;
    }
    return 1;
}
fn main() -> i32 {
    if (f(1, 1) != 1) {
        abort();
    }
    return 0;
}
