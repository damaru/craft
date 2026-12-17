// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021124-1.c
// tags: portable c89
fn foo(u: c_uint) -> c_uint {
    var s: c_uint = u >> 32;
    return s & (65535 as c_uint);
}
