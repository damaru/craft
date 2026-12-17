// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48305.c
// tags: portable c89
// c-note: C converts both sides to unsigned for the xor with 1U;
// c-note: spelled with explicit c_uint casts and a bool result.
fn foo(x: i32) -> i32 {
    var a: c_uint = (x as c_uint) ^ (1 as c_uint);
    var b: c_uint = (x as c_uint) ^ (1 as c_uint);
    var r: i32 = if (a == b) { 1 } else { 0 };
    return r;
}
