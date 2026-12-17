// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030707-1.c
// tags: portable c89
// c-note: 0x80000000 is composed as 32768 << 16 in c_uint (the
// c-note: literal trips E313); the test is done in c_uint so the
// c-note: sign bit value fits.
fn foo(m: i32) -> i32 {
    var half: c_uint = 32768;
    var signbit: c_uint = half << (16 as c_uint);
    var masked: c_uint = (m as c_uint) & signbit;
    return (masked == (0 as c_uint)) as i32;
}
