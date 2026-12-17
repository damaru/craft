// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34130.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abs becomes the plain helper myabs (the C tests
// c-note: only pass small values, so INT_MIN overflow never arises).
extern "C" {
    fn abort() -> void;
}
fn myabs(v: i32) -> i32 {
    if (v < 0) {
        return -v;
    }
    return v;
}
fn foo(i: i32) -> i32 {
    return -2 * myabs(i - 2);
}
fn main() -> i32 {
    if (foo(1) != -2 || foo(3) != -2) {
        abort();
    }
    return 0;
}
