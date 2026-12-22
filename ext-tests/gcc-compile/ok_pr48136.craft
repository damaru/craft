// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48136.c
// tags: portable c89
// c-note: C converts both operands to unsigned for the xor with 5U;
// c-note: spelled with explicit c_uint casts and a bool result.
fn foo(x: i32, y: i32) -> i32 {
    var a: c_uint = (x as c_uint) ^ (5 as c_uint);
    var b: c_uint = (y as c_uint) ^ (1 as c_uint);
    var r: i32 = if (a == b) { 1 } else { 0 };
    return r;
}
