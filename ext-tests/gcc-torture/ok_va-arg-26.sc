// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-26.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f
// c-note: takes the sole trailing double (7.0 from the sole call) as
// c-note: a plain f64 parameter and returns it, as va_arg delivered.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(f1: f32, f2: f32, f3: f32, f4: f32, f5: f32, f6: f32, vd: f64) -> f64 {
    return vd;
}
fn main() -> i32 {
    if (f(1.0 as f32, 2.0 as f32, 3.0 as f32, 4.0 as f32, 5.0 as f32, 6.0 as f32, 7.0) != 7.0) {
        abort();
    }
    exit(0);
    return 0;
}
