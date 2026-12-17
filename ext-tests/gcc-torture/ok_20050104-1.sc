// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050104-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: __LONG_LONG_MAX__ is resolved by composing the maximum as
// c-note: (1 << 63) - 1 in c_longlong, so min is 0 - max - 1.
extern "C" {
    fn abort() -> void;
}
fn min_ll() -> c_longlong {
    var mx: c_longlong = ((1 as c_longlong) << 63) - 1;
    return (0 as c_longlong) - mx - 1;
}
fn foo(j: c_longlong) -> void {
    if (j > (10 as c_longlong) || j < min_ll()) {
        abort();
    }
}
fn main() -> i32 {
    foo(10 as c_longlong);
    return 0;
}
