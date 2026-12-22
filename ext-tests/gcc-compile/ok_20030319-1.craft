// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030319-1.c
// tags: portable c89
// c-note: a is a var parameter because the body writes its fields.
struct INT_64 {
    digits: [4]c_ushort,
}
fn int_64_com(var a: INT_64) -> INT_64 {
    a.digits[0] = a.digits[0] ^ 65535;
    a.digits[1] = a.digits[1] ^ 65535;
    a.digits[2] = a.digits[2] ^ 65535;
    a.digits[3] = a.digits[3] ^ 65535;
    return a;
}
