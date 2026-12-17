// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-18.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f
// c-note: takes the three trailing int arguments concretely
// c-note: (10, 11, 12 from the sole call, note the C call passes
// c-note: ints after nine doubles) and stdarg.h is dropped.
type L = f64;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(p0: L, p1: L, p2: L, p3: L, p4: L, p5: L, p6: L, p7: L, p8: L, v0: i32, v1: i32, v2: i32) -> void {
    if (v0 != 10) {
        abort();
    }
    if (v1 != 11) {
        abort();
    }
    if (v2 != 12) {
        abort();
    }
    return;
}
fn main() -> i32 {
    f(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10, 11, 12);
    exit(0);
    return 0;
}
