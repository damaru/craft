// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/900216-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definition normalised to
// c-note: typed parameters (a/b are implicit i32 and unused). The
// c-note: load through p is inside unsafe; 134U is 134 as c_uint.
fn foo(p: ptr c_ushort, a: i32, b: i32) -> i32 {
    var x: c_uint = 0;
    unsafe {
        x = p[0] as c_uint;
    }
    if (x == (134 as c_uint)) {
        return 1;
    }
    return 0;
}
