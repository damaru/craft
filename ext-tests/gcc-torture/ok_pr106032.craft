// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr106032.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attribute is dropped; __builtin_abort
// c-note: becomes abort. *y is read in unsafe (only when x < 0,
// c-note: as in C).
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: i32, y: ptr i32) -> i32 {
    var a: i32 = 0;
    if (x < 0) {
        unsafe {
            a = *y;
        }
    }
    return a;
}
fn main() -> i32 {
    var a: i32 = 42;
    if (foo_fn(0, null) != 0 || foo_fn(1, null) != 0) {
        abort();
    }
    if (foo_fn(-1, (&a) as ptr i32) != 42 || foo_fn(-42, (&a) as ptr i32) != 42) {
        abort();
    }
    return 0;
}
