// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980701-1.c
// tags: portable c89
// c-note: the uninitialised unsigned char locals are zero here and
// c-note: the C integer promotions are spelled with casts to i32.
fn func() -> c_short {
    var x: c_uchar = 0 as c_uchar;
    var y: c_uchar = 0 as c_uchar;
    return (((y as i32) | ((x as i32) << 8)) as c_short);
}
