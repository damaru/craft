// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-12.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f takes
// c-note: the three trailing double arguments concretely (10., 11.,
// c-note: 0. from the sole call) and stdarg.h is dropped; typedef
// c-note: double becomes f64.
type L = f64;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(p0: L, p1: L, p2: L, p3: L, p4: L, p5: L, p6: L, p7: L, p8: L, v0: L, v1: L, v2: L) -> void {
    if (v0 != 10.0) {
        abort();
    }
    if (v1 != 11.0) {
        abort();
    }
    if (v2 != 0.0) {
        abort();
    }
    return;
}
fn main() -> i32 {
    f(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 0.0);
    exit(0);
    return 0;
}
