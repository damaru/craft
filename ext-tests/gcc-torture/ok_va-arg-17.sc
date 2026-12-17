// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-17.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so
// c-note: vafunction takes the nine trailing double arguments
// c-note: concretely (1. .. 9. from the sole call) and checks them
// c-note: in order; typedef double becomes f64; the empty dummy
// c-note: string becomes a c_char array.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn vafunction(dummy: ptr c_char, v0: f64, v1: f64, v2: f64, v3: f64, v4: f64, v5: f64, v6: f64, v7: f64, v8: f64) -> void {
    if (v0 != 1.0) {
        abort();
    }
    if (v1 != 2.0) {
        abort();
    }
    if (v2 != 3.0) {
        abort();
    }
    if (v3 != 4.0) {
        abort();
    }
    if (v4 != 5.0) {
        abort();
    }
    if (v5 != 6.0) {
        abort();
    }
    if (v6 != 7.0) {
        abort();
    }
    if (v7 != 8.0) {
        abort();
    }
    if (v8 != 9.0) {
        abort();
    }
    return;
}
fn main() -> i32 {
    var empty: [1]c_char = [0 as c_char];
    vafunction((&empty[0]) as ptr c_char, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0);
    exit(0);
    return 0;
}
