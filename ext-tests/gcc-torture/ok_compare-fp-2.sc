// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/compare-fp-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(x: f64, y: f64) -> i32 {
    if ((x > y) && ((x as i32) == (y as i32))) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(1.3, 1.0) == 0) {
        abort();
    }
    return 0;
}
