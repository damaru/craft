// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39501.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the min1/max1/min2/max2 function-like macros and the
// c-note: token-pasting F(type,n) macro are expanded by hand into
// c-note: eight plain fns; each ternary becomes an if/else return.
// c-note: __attribute__((noinline)) is dropped. The C checks are
// c-note: kept in order (0.f becomes 0.0).
extern "C" { fn abort() -> void; fn exit(status: c_int) -> void; }
fn float_min1(a: f32, b: f32) -> f32 {
    if (a < b) { return a; }
    return b;
}
fn float_min2(a: f32, b: f32) -> f32 {
    if (a <= b) { return a; }
    return b;
}
fn float_max1(a: f32, b: f32) -> f32 {
    if (a > b) { return a; }
    return b;
}
fn float_max2(a: f32, b: f32) -> f32 {
    if (a >= b) { return a; }
    return b;
}
fn double_min1(a: f64, b: f64) -> f64 {
    if (a < b) { return a; }
    return b;
}
fn double_min2(a: f64, b: f64) -> f64 {
    if (a <= b) { return a; }
    return b;
}
fn double_max1(a: f64, b: f64) -> f64 {
    if (a > b) { return a; }
    return b;
}
fn double_max2(a: f64, b: f64) -> f64 {
    if (a >= b) { return a; }
    return b;
}
fn main() -> i32 {
    if (float_min1(0.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (float_min1(0.0 - 1.0, 0.0) != 0.0 - 1.0) { abort(); }
    if (float_min1(0.0, 1.0) != 0.0) { abort(); }
    if (float_min1(1.0, 0.0) != 0.0) { abort(); }
    if (float_min1(0.0 - 1.0, 1.0) != 0.0 - 1.0) { abort(); }
    if (float_min1(1.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (float_max1(0.0, 0.0 - 1.0) != 0.0) { abort(); }
    if (float_max1(0.0 - 1.0, 0.0) != 0.0) { abort(); }
    if (float_max1(0.0, 1.0) != 1.0) { abort(); }
    if (float_max1(1.0, 0.0) != 1.0) { abort(); }
    if (float_max1(0.0 - 1.0, 1.0) != 1.0) { abort(); }
    if (float_max1(1.0, 0.0 - 1.0) != 1.0) { abort(); }
    if (float_min2(0.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (float_min2(0.0 - 1.0, 0.0) != 0.0 - 1.0) { abort(); }
    if (float_min2(0.0, 1.0) != 0.0) { abort(); }
    if (float_min2(1.0, 0.0) != 0.0) { abort(); }
    if (float_min2(0.0 - 1.0, 1.0) != 0.0 - 1.0) { abort(); }
    if (float_min2(1.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (float_max2(0.0, 0.0 - 1.0) != 0.0) { abort(); }
    if (float_max2(0.0 - 1.0, 0.0) != 0.0) { abort(); }
    if (float_max2(0.0, 1.0) != 1.0) { abort(); }
    if (float_max2(1.0, 0.0) != 1.0) { abort(); }
    if (float_max2(0.0 - 1.0, 1.0) != 1.0) { abort(); }
    if (float_max2(1.0, 0.0 - 1.0) != 1.0) { abort(); }
    if (double_min1(0.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (double_min1(0.0 - 1.0, 0.0) != 0.0 - 1.0) { abort(); }
    if (double_min1(0.0, 1.0) != 0.0) { abort(); }
    if (double_min1(1.0, 0.0) != 0.0) { abort(); }
    if (double_min1(0.0 - 1.0, 1.0) != 0.0 - 1.0) { abort(); }
    if (double_min1(1.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (double_max1(0.0, 0.0 - 1.0) != 0.0) { abort(); }
    if (double_max1(0.0 - 1.0, 0.0) != 0.0) { abort(); }
    if (double_max1(0.0, 1.0) != 1.0) { abort(); }
    if (double_max1(1.0, 0.0) != 1.0) { abort(); }
    if (double_max1(0.0 - 1.0, 1.0) != 1.0) { abort(); }
    if (double_max1(1.0, 0.0 - 1.0) != 1.0) { abort(); }
    if (double_min2(0.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (double_min2(0.0 - 1.0, 0.0) != 0.0 - 1.0) { abort(); }
    if (double_min2(0.0, 1.0) != 0.0) { abort(); }
    if (double_min2(1.0, 0.0) != 0.0) { abort(); }
    if (double_min2(0.0 - 1.0, 1.0) != 0.0 - 1.0) { abort(); }
    if (double_min2(1.0, 0.0 - 1.0) != 0.0 - 1.0) { abort(); }
    if (double_max2(0.0, 0.0 - 1.0) != 0.0) { abort(); }
    if (double_max2(0.0 - 1.0, 0.0) != 0.0) { abort(); }
    if (double_max2(0.0, 1.0) != 1.0) { abort(); }
    if (double_max2(1.0, 0.0) != 1.0) { abort(); }
    if (double_max2(0.0 - 1.0, 1.0) != 1.0) { abort(); }
    if (double_max2(1.0, 0.0 - 1.0) != 1.0) { abort(); }
    exit(0);
    return 0;
}
