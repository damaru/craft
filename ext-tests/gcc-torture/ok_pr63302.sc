// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr63302.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the USE_INT128 (__int128) branch is dropped, there is no
// c-note: SafeC __int128 type; the USE_LLONG branch checked here is
// c-note: the 64-bit long long configuration. noinline/noclone
// c-note: attributes are dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn bar_fn(x: c_longlong) -> i32 {
    var big: c_longlong = (-1 as c_longlong) << (31 as c_longlong);
    var v: c_longlong = x & (big | (2047 as c_longlong));
    if (v == (0 as c_longlong) || v == big) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var b31: c_longlong = (1 as c_longlong) << (31 as c_longlong);
    var nb31: c_longlong = (-1 as c_longlong) << (31 as c_longlong);
    if (bar_fn(0 as c_longlong) != 1 || bar_fn(1 as c_longlong) != 0 || bar_fn(2048 as c_longlong) != 1 || bar_fn(2049 as c_longlong) != 0 || bar_fn(b31) != 0 || bar_fn(nb31) != 1 || bar_fn(nb31 | (1 as c_longlong)) != 0 || bar_fn(nb31 | (2048 as c_longlong)) != 1 || bar_fn(nb31 | (2049 as c_longlong)) != 0) {
        abort();
    }
    return 0;
}
