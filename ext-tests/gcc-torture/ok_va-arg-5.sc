// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-5.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so both
// c-note: fns take the four trailing floating arguments concretely
// c-note: from the sole calls; long double has no SafeC spelling and
// c-note: maps to f64 (the literals are the same decimal values).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn va_double(n: i32, v0: f64, v1: f64, v2: f64, v3: f64) -> void {
    if (v0 != 3.141592) {
        abort();
    }
    if (v1 != 2.71827) {
        abort();
    }
    if (v2 != 2.2360679) {
        abort();
    }
    if (v3 != 2.1474836) {
        abort();
    }
    return;
}
fn va_long_double(n: i32, v0: f64, v1: f64, v2: f64, v3: f64) -> void {
    if (v0 != 3.141592) {
        abort();
    }
    if (v1 != 2.71827) {
        abort();
    }
    if (v2 != 2.2360679) {
        abort();
    }
    if (v3 != 2.1474836) {
        abort();
    }
    return;
}
fn main() -> i32 {
    va_double(4, 3.141592, 2.71827, 2.2360679, 2.1474836);
    va_long_double(4, 3.141592, 2.71827, 2.2360679, 2.1474836);
    exit(0);
    return 0;
}
