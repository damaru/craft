// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr108540-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the noipa attribute is dropped; d is a var parameter
// c-note: (reassigned); __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: i32, var d: f64) -> i32 {
    if (x == 42) {
        d = -0.0;
    }
    if (d == 0.0) {
        return 42;
    }
    return 12;
}
fn main() -> i32 {
    if (foo_fn(42, 5.0) != 42 || foo_fn(42, 0.0) != 42 || foo_fn(42, -0.0) != 42 || foo_fn(10, 5.0) != 12 || foo_fn(10, 0.0) != 42 || foo_fn(10, -0.0) != 42) {
        abort();
    }
    return 0;
}
