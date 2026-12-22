// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35456.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. __builtin_signbit(y)
// c-note: is rewritten through the reciprocal: y is negative zero
// c-note: exactly when 1.0 / y is negative infinity, which happens
// c-note: iff y == 0.0 and the reciprocal is negative.
extern "C" {
    fn abort() -> void;
}
fn not_fabs(x: f64) -> f64 {
    if (x >= 0.0) {
        return x;
    }
    return -x;
}
fn main() -> i32 {
    var x: f64 = -0.0;
    var y: f64 = not_fabs(x);
    var inv: f64 = 1.0 / y;
    if (!(y == 0.0 && inv < 0.0)) {
        abort();
    }
    return 0;
}
