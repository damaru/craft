// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-7.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: -fgnu89-inline/inline is dropped; va_list/va_start/va_arg
// c-note: have no SafeC equivalent, so debug takes the three trailing
// c-note: int arguments concretely (8, 9, 10 from the sole call)
// c-note: after the seven int and nine double named arguments.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn debug(i1: i32, i2: i32, i3: i32, i4: i32, i5: i32, i6: i32, i7: i32, f1: f64, f2: f64, f3: f64, f4: f64, f5: f64, f6: f64, f7: f64, f8: f64, f9: f64, v0: i32, v1: i32, v2: i32) -> void {
    if (v0 != 8) {
        abort();
    }
    if (v1 != 9) {
        abort();
    }
    if (v2 != 10) {
        abort();
    }
    return;
}
fn main() -> i32 {
    debug(1, 2, 3, 4, 5, 6, 7, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 8, 9, 10);
    exit(0);
    return 0;
}
