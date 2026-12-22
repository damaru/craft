// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr50650.c
// tags: portable c89
// c-note: for (i = 8; i--; x <<= 1) is sequenced by hand: the
// c-note: post-decrement test, the body (using x before the shift),
// c-note: then the shift as the C for step.
fn foo(var x: c_uint, var y: c_uint) -> c_uint {
    var i: i32 = 8;
    while (true) {
        var old: i32 = i;
        i = i - 1;
        if (old == 0) {
            break;
        }
        var cond: bool = ((x ^ y) & (128 as c_uint)) != (0 as c_uint);
        var tv: c_uint = if (cond) { 79 as c_uint } else { 0 as c_uint };
        y = y ^ tv;
        x = x << (1 as c_uint);
    }
    return y;
}
