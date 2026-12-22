// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr66940.c
// tags: portable c89 needs-libc gcc-ext
// c-note: LLONG_MAX/LLONG_MIN are composed through a u64 local
// c-note: (large literals are rejected in c_longlong contexts);
// c-note: noinline/noclone dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(ival: c_longlong) -> c_longlong {
    var mxu: u64 = 9223372036854775807;
    var mx: c_longlong = mxu as c_longlong;
    if ((ival <= (0 as c_longlong))) {
        return ((0 as c_longlong) - mx) - (1 as c_longlong);
    }
    return mx;
}
fn main() -> i32 {
    var mxu: u64 = 9223372036854775807;
    var mx: c_longlong = mxu as c_longlong;
    var mn: c_longlong = ((0 as c_longlong) - mx) - (1 as c_longlong);
    if (foo_fn(-1 as c_longlong) != mn) {
        abort();
    }
    if (foo_fn(1 as c_longlong) != mx) {
        abort();
    }
    return 0;
}
