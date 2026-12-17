// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52533.c
// tags: portable c89
// c-note: integer promotion for x >> 4 / x & 0x0f is spelled in i32
// c-note: with an explicit cast back to c_uchar; stores are in unsafe.
fn foo(x: c_uchar) -> i32 {
    if (x <= (9 as c_uchar)) {
        return ('0' as i32) + (x as i32);
    } else if (x <= (15 as c_uchar)) {
        return ('a' as i32) + ((x as i32) - 10);
    } else {
        return 0;
    }
}
fn bar(x: c_uchar, y: ptr c_uchar) -> void {
    var hi: c_uchar = ((x as i32) >> 4) as c_uchar;
    var lo: c_uchar = ((x as i32) & 15) as c_uchar;
    unsafe {
        y[0 as usize] = foo(hi) as c_uchar;
        y[1 as usize] = foo(lo) as c_uchar;
    }
}
