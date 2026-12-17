// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98229.c
// tags: portable c89
// c-note: ~0U is 4294967295; built as ~0 in c_uint, then widened.
fn foo(x: c_ulonglong) -> c_ulonglong {
    var m: c_uint = 0;
    m = ~m;
    return x % (m as c_ulonglong);
}
