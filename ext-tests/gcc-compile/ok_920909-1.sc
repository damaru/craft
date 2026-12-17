// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920909-1.c
// tags: portable c89
fn f(a: c_longlong, b: c_longlong) -> c_longlong {
    return a << b;
}
