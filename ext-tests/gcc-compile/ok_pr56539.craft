// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56539.c
// tags: portable c89
// c-note: indexing and dereferencing x are inside unsafe; the
// c-note: arithmetic is done in i32 and converted to c_short on
// c-note: return. '0' is spelled 48.
fn foo(x: ptr const c_char, y: c_uint) -> c_short {
    if (y > (1 as c_uint)) {
        var ch: i32 = 0;
        unsafe {
            ch = x[(y - (1 as c_uint)) as usize] as i32;
        }
        var sub: c_short = foo(x, y - (1 as c_uint));
        return ((ch - 48) + (10 * (sub as i32))) as c_short;
    }
    var ch0: i32 = 0;
    unsafe {
        ch0 = (*x) as i32;
    }
    return (ch0 - 48) as c_short;
}
