// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr109008.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the noipa attribute is dropped; __DBL_EPSILON__
// c-note: spells its concrete value 2.220446049250313e-16.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(eps: f64) -> f64 {
    var d: f64 = 1.0 + eps;
    if (d == 1.0) {
        return eps;
    }
    return 0.0;
}
fn main() -> i32 {
    var eps: f64 = 2.220446049250313e-16 / 8.0;
    if (foo_fn(eps) == 0.0) {
        abort();
    }
    return 0;
}
