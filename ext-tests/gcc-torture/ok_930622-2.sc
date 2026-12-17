// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930622-2.c
// tags: portable c89 needs-libc
// c-note: long double has no SafeC spelling and maps to f64; the LL
// c-note: literal becomes an explicit as c_longlong on 10.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ll_to_ld(n: c_longlong) -> f64 {
    return n as f64;
}
fn ld_to_ll(n: f64) -> c_longlong {
    return n as c_longlong;
}
fn main() -> i32 {
    if (ll_to_ld(10 as c_longlong) != 10.0) {
        abort();
    }
    if (ld_to_ll(10.0) != (10 as c_longlong)) {
        abort();
    }
    exit(0);
    return 0;
}
