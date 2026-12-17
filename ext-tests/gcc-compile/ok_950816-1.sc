// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950816-1.c
// tags: portable c89
// c-note: the local float f (which shadows the fn name) is renamed
// c-note: fval and zero-initialised (uninitialised in C). The cast
// c-note: sequence (unsigned char)f / 256 is spelled with explicit
// c-note: conversions through i32.
fn f() -> i32 {
    var b: [2]c_uchar = [0, ..];
    var fval: f32 = 0.0;
    b[0] = (((fval as c_uchar) as i32) / 256) as c_uchar;
    return 0;
}
