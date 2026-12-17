// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/compare-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32) -> i32 {
    if ((x <= y) && ((x as c_uint) >= (y as c_uint))) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(-1, 0) == 0) {
        abort();
    }
    return 0;
}
