// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990913-1.c
// tags: portable c89
// c-note: uninitialized unsigned char locals are zero-initialized;
// c-note: the BCD arithmetic is widened to i32 then cast back.
fn f() -> i32 {
    var hrs: c_uchar = 0;
    var min: c_uchar = 0;
    min = ((((min as i32) / 10) << 4) + ((min as i32) % 10)) as c_uchar;
    hrs = ((((hrs as i32) / 10) << 4) + ((hrs as i32) % 10)) as c_uchar;
    return (hrs as i32) + (min as i32);
}
