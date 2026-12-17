// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-7.c
// tags: portable c89 needs-cpp
// c-note: #ifdef __BYTE_ORDER__ resolved to its little-endian branch (the
// c-note: target byte order); union bit-field b is modelled as the low
// c-note: bits of a: (a & mask), the value the LE allocation of b gives.
// c-note: Reading the var global union is inside unsafe.

union U_u { a: i32, b: c_uint }
var u: U_u = U_u { a: 0x12345678, b: 0 as c_uint };
fn main() -> i32 {
    var bv: c_uint = 0 as c_uint;
    unsafe {
        bv = (u.a as c_uint) & (16777215 as c_uint);
    }
    return (bv as i32) - 0x345678;
}
