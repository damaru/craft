// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010706-1.c
// tags: portable c89
fn foo(x: c_uint) -> c_uint {
    return (x << (1 as c_uint)) | (x >> (31 as c_uint));
}