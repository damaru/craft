// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-6.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so f
// c-note: takes the nine trailing arguments concretely with their
// c-note: C types (i32, c_longlong, i32, f64 for long double, i32,
// c-note: i32, c_longlong, i32, f64) from the sole call; the large
// c-note: long long literals come from a u64 wrapper fn ll.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ll(x: u64) -> c_longlong {
    return x as c_longlong;
}
fn f(n: i32, v0: i32, v1: c_longlong, v2: i32, v3: f64, v4: i32, v5: i32, v6: c_longlong, v7: i32, v8: f64) -> void {
    if (v0 != 10) {
        abort();
    }
    if (v1 != ll(10000000000)) {
        abort();
    }
    if (v2 != 11) {
        abort();
    }
    if (v3 != 3.14) {
        abort();
    }
    if (v4 != 12) {
        abort();
    }
    if (v5 != 13) {
        abort();
    }
    if (v6 != ll(20000000000)) {
        abort();
    }
    if (v7 != 14) {
        abort();
    }
    if (v8 != 2.72) {
        abort();
    }
    return;
}
fn main() -> i32 {
    f(4, 10, ll(10000000000), 11, 3.14, 12, 13, ll(20000000000), 14, 2.72);
    exit(0);
    return 0;
}
