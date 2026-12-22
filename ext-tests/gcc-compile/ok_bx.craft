// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bx.c
// tags: portable c89
// c-note: unsigned becomes c_uint. The ?: expressions become if/else
// c-note: through a temporary; ~0u is spelled (0 - 1) in c_uint.
fn good(src: c_uint, o5: c_uint, w5: c_uint) -> c_uint {
    var t: c_uint = 0;
    if (w5 == (0 as c_uint)) {
        var m: c_uint = (0 as c_uint) - (1 as c_uint);
        t = m << o5;
    } else {
        t = (1 as c_uint) << o5;
    }
    return src & (~t);
}
fn bad(src: c_uint, o5: c_uint, w5: c_uint) -> c_uint {
    var t: c_uint = 0;
    if (w5 == (0 as c_uint)) {
        var m: c_uint = (0 as c_uint) - (1 as c_uint);
        t = ~(m << o5);
    } else {
        t = ~((1 as c_uint) << o5);
    }
    return src & t;
}
