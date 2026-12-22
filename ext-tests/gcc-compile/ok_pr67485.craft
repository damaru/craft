// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr67485.c
// tags: portable c89 needs-cpp
// c-note: __LONG_MAX__ from limits.h is not exposed by cinclude (TI-31) and
// c-note: the literal would hit E313 with a cast suffix, so it is held in a
// c-note: typed c_longlong local with no cast and converted to c_long.
fn foo(x: c_long) -> c_long {
    var maxv: c_longlong = 9223372036854775807;
    return x * (maxv as c_long);
}
