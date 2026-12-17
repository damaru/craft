// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93333.c
// tags: portable c89
// c-note: shift counts convert to the left operand type
// c-note: (c_ulong for e, c_uint for i, per translation notes).
fn foo(b: c_uint, c: i32, d: i32, var e: c_ulong, x: i32, y: i32, g: i32, h: i32, var i: c_uint) -> c_uint {
    e = e >> (b as c_ulong);
    var amt: c_ulong = e & (31 as c_ulong);
    i = i >> (amt as c_uint);
    return i & (1 as c_uint);
}
