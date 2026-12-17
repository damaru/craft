// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divconst-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: 10000000000LL and 100000000000LL are built as products of
// c_longlong values that fit i32 literals (100000 * 100000 and
// c-note: 1000000 * 100000), avoiding out-of-range literals.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_longlong) -> c_longlong {
    var d: c_longlong = (100000 as c_longlong) * (100000 as c_longlong);
    return x / d;
}
fn main() -> i32 {
    var big: c_longlong = (100000 as c_longlong) * (100000 as c_longlong);
    var big2: c_longlong = (1000000 as c_longlong) * (100000 as c_longlong);
    if (f(big) != (1 as c_longlong) || f(big2) != (10 as c_longlong)) {
        abort();
    }
    exit(0);
    return 0;
}
